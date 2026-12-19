// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "TypeManager.h"
#include <print>

namespace Syn
{
    namespace
    {
        std::string CleanTypeName(const std::string& rawSig)
        {
            std::string name = rawSig;
            size_t lt = rawSig.find("TypeInfo<");
            if (lt != std::string::npos) {
                lt += 9;
                size_t gt = rawSig.find(">::", lt);
                if (gt != std::string::npos && gt > lt) {
                    name = rawSig.substr(lt, gt - lt);
                }
            } else {
                size_t eq = rawSig.find("T = ");
                if (eq != std::string::npos) {
                    eq += 4;
                    size_t end = rawSig.find_first_of(";]", eq);
                    if (end != std::string::npos && end > eq) {
                        name = rawSig.substr(eq, end - eq);
                    }
                }
            }

            auto stripPrefix = [](std::string& s, const char* prefix) {
                const size_t len = std::char_traits<char>::length(prefix);
                if (s.rfind(prefix, 0) == 0) s.erase(0, len);
            };
            stripPrefix(name, "struct ");
            stripPrefix(name, "class ");
            stripPrefix(name, "enum ");
            stripPrefix(name, "Syn::");
            while (!name.empty() && name.back() == ' ') name.pop_back();
            return name.empty() ? rawSig : name;
        }
    }

    TypeManager& TypeManager::Get()
    {
        static TypeManager instance;
        return instance;
    }

    TypeID TypeManager::GetOrRegisterID(const std::string& typeName)
    {
        std::scoped_lock lock(_mtx);

        auto it = _registry.find(typeName);
        if (it != _registry.end())
            return it->second;

        TypeID newID = _counter++;
        _registry[typeName] = newID;
        if (_idToName.size() <= newID) _idToName.resize(newID + 1);
        _idToName[newID] = CleanTypeName(typeName);

        return newID;
    }

    std::string TypeManager::GetTypeName(TypeID id) const
    {
        std::scoped_lock lock(_mtx);
        if (id < _idToName.size() && !_idToName[id].empty()) {
            return _idToName[id];
        }
        return "Component#" + std::to_string(id);
    }
}