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

#include "RenderTargetGroup.h"
#include "Engine/Logger/SynLog.h"

namespace Syn::Vk {

    void RenderTargetGroup::AddAttachment(const std::string& name, const ImageConfig& config, bool enabled) {
        if (_width == 0 || _height == 0) {
            _width = config.width;
            _height = config.height;
        }

        AttachmentEntry entry{};
        entry.config = config;
        entry.config.width = _width;
        entry.config.height = _height;
        entry.enabled = enabled;
        if (enabled) {
            entry.image = std::make_unique<Image>(entry.config);
        }

        _attachments[name] = std::move(entry);
    }

    void RenderTargetGroup::Resize(uint32_t width, uint32_t height) {
        if (_width == width && _height == height) {
            return;
        }

        _width = width;
        _height = height;

        for (auto& [name, entry] : _attachments) {
            entry.config.width = width;
            entry.config.height = height;
        }

        CreateOrRecreateImages();
    }

    bool RenderTargetGroup::ConfigureAttachment(const std::string& name, bool enabled, VkSampleCountFlagBits samples) {
        auto it = _attachments.find(name);
        if (it == _attachments.end()) {
            return false;
        }

        auto& entry = it->second;
        bool changed = false;

        if (!enabled) {
            if (entry.enabled || entry.image != nullptr) {
                entry.enabled = false;
                entry.config.samples = samples;
                entry.image.reset();
                changed = true;
            }
            return changed;
        }

        bool needsCreate = !entry.enabled || !entry.image
            || entry.config.samples != samples
            || entry.config.width != _width
            || entry.config.height != _height;

        entry.enabled = true;
        entry.config.samples = samples;
        entry.config.width = _width;
        entry.config.height = _height;

        if (needsCreate) {
            entry.image.reset();
            if (_width > 0 && _height > 0) {
                entry.image = std::make_unique<Image>(entry.config);
            }
            changed = true;
        }

        return changed;
    }

    bool RenderTargetGroup::HasAttachment(const std::string& name) const {
        return _attachments.find(name) != _attachments.end();
    }

    std::vector<std::string> RenderTargetGroup::GetAttachmentNames() const {
        std::vector<std::string> names;
        names.reserve(_attachments.size());
        for (const auto& [name, entry] : _attachments) {
            if (entry.enabled && entry.image) {
                names.push_back(name);
            }
        }
        return names;
    }

    Image* RenderTargetGroup::GetImage(const std::string& name) const {
        auto it = _attachments.find(name);
        if (it != _attachments.end()) {
            return it->second.image.get();
        }

        SYN_ASSERT(false, ("RenderTargetGroup: Image not found - " + name).c_str());
        return nullptr;
    }

    void RenderTargetGroup::CreateOrRecreateImages() {
        for (auto& [name, entry] : _attachments) {
            entry.image.reset();
            if (entry.enabled && _width > 0 && _height > 0) {
                entry.image = std::make_unique<Image>(entry.config);
            }
        }
    }
}
