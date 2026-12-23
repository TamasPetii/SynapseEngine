import("core.base.json")

local cpp_keywords = {
    alignas = true, alignof = true, ["and"] = true, and_eq = true, asm = true,
    auto = true, bitand = true, bitor = true, bool = true, ["break"] = true,
    case = true, catch = true, char = true, char8_t = true, char16_t = true,
    char32_t = true, class = true, compl = true, concept = true, const = true,
    consteval = true, constexpr = true, constinit = true, const_cast = true,
    continue = true, co_await = true, co_return = true, co_yield = true,
    decltype = true, default = true, delete = true, ["do"] = true, double = true,
    dynamic_cast = true, ["else"] = true, enum = true, explicit = true,
    export = true, extern = true, ["false"] = true, float = true, ["for"] = true,
    friend = true, ["goto"] = true, ["if"] = true, inline = true, int = true,
    long = true, mutable = true, namespace = true, new = true, noexcept = true,
    ["not"] = true, not_eq = true, nullptr = true, operator = true, ["or"] = true,
    or_eq = true, private = true, protected = true, public = true, register = true,
    reinterpret_cast = true, requires = true, ["return"] = true, short = true,
    signed = true, sizeof = true, static = true, static_assert = true,
    static_cast = true, struct = true, switch = true, template = true, this = true,
    thread_local = true, throw = true, ["true"] = true, try = true, typedef = true,
    typeid = true, typename = true, union = true, unsigned = true, using = true,
    virtual = true, void = true, volatile = true, wchar_t = true, ["while"] = true,
    xor = true, xor_eq = true,
}

local function to_pascal(snake)
    local out = {}
    for part in snake:gmatch("[^_]+") do
        table.insert(out, part:sub(1, 1):upper() .. part:sub(2))
    end
    return table.concat(out)
end

local function validate_identifier(key, full_path)
    if not key:match("^[a-z_][a-z0-9_]*$") then
        raise("locgen: invalid key '%s' at '%s' (must match ^[a-z_][a-z0-9_]*$)", key, full_path)
    end
    if cpp_keywords[key] then
        raise("locgen: key '%s' at '%s' is a reserved C++ keyword", key, full_path)
    end
end

local function sorted_keys(tbl)
    local names = {}
    for k, _ in pairs(tbl) do
        table.insert(names, k)
    end
    table.sort(names)
    return names
end

local function emit_node(lines, node, prefix, indent, flat_keys)
    local keys = sorted_keys(node)
    local sub_objects = {}
    local leaves = {}

    for _, k in ipairs(keys) do
        if prefix == "" and k == "meta" then
            goto continue
        end

        local full_path = (prefix == "") and k or (prefix .. "." .. k)
        validate_identifier(k, full_path)

        local val = node[k]
        if type(val) == "table" then
            table.insert(sub_objects, { name = k, path = full_path, data = val })
        elseif type(val) == "string" then
            table.insert(leaves, { name = k, path = full_path })
            flat_keys[full_path] = true
        else
            raise("locgen: unsupported value type '%s' at '%s'", type(val), full_path)
        end

        ::continue::
    end

    for _, sub in ipairs(sub_objects) do
        local struct_name = to_pascal(sub.name) .. "Keys"
        table.insert(lines, indent .. "struct " .. struct_name .. " {")
        emit_node(lines, sub.data, sub.path, indent .. "    ", flat_keys)
        table.insert(lines, indent .. "} " .. sub.name .. "{};")
        table.insert(lines, "")
    end

    for _, leaf in ipairs(leaves) do
        table.insert(lines, string.format('%sTextKey %s { "%s" };', indent, leaf.name, leaf.path))
    end

    if #leaves == 0 and #lines > 0 and lines[#lines] == "" then
        table.remove(lines)
    end
end

local function collect_flat_keys(node, prefix, out_keys)
    for k, val in pairs(node) do
        if prefix == "" and k == "meta" then
            goto continue
        end
        local full_path = (prefix == "") and k or (prefix .. "." .. k)
        if type(val) == "table" then
            collect_flat_keys(val, full_path, out_keys)
        elseif type(val) == "string" then
            out_keys[full_path] = true
        end
        ::continue::
    end
end

local function validate_translations(loc_dir, ref_keys)
    for _, file in ipairs(os.files(path.join(loc_dir, "*.json"))) do
        local name = path.filename(file)
        if name ~= "en.json" then
            local data = json.loadfile(file)
            local lang_keys = {}
            collect_flat_keys(data, "", lang_keys)

            local missing = {}
            local extra = {}
            for k, _ in pairs(ref_keys) do
                if not lang_keys[k] then table.insert(missing, k) end
            end
            for k, _ in pairs(lang_keys) do
                if not ref_keys[k] then table.insert(extra, k) end
            end

            if #missing > 0 then
                table.sort(missing)
                cprint("${yellow}locgen: %s is missing %d key(s): %s${clear}", name, #missing, table.concat(missing, ", "))
            end
            if #extra > 0 then
                table.sort(extra)
                cprint("${yellow}locgen: %s has %d unknown key(s): %s${clear}", name, #extra, table.concat(extra, ", "))
            end
        end
    end
end

function generate(project_dir)
    local loc_dir = path.join(project_dir, "Editor", "Localization", "Languages")
    local en_path = path.join(loc_dir, "en.json")
    local out_path = path.join(project_dir, "Editor", "Localization", "Generated", "Keys.h")

    if not os.isfile(en_path) then
        raise("locgen: reference file not found: %s", en_path)
    end

    local root = json.loadfile(en_path)
    local flat_keys = {}
    local lines = {
        "// AUTO-GENERATED from Editor/Localization/Languages/en.json. Do not edit manually.",
        "// Run `xmake locgen` to regenerate after updating en.json.",
        "",
        "#pragma once",
        '#include "Editor/Localization/TextKey.h"',
        "",
        "namespace Syn",
        "{",
        "    struct LocalizationKeys {",
    }

    emit_node(lines, root, "", "        ", flat_keys)

    table.insert(lines, "    };")
    table.insert(lines, "")
    table.insert(lines, "    inline constexpr LocalizationKeys keys{};")
    table.insert(lines, "}")
    table.insert(lines, "")

    local content = table.concat(lines, "\n")
    local existing = os.isfile(out_path) and io.readfile(out_path) or nil

    if existing ~= content then
        os.mkdir(path.directory(out_path))
        io.writefile(out_path, content)
        print("locgen: updated " .. path.relative(out_path, project_dir))
    end

    validate_translations(loc_dir, flat_keys)
end
