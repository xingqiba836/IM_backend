#pragma once

#include <map>
#include <string>

struct SectionInfo {
    SectionInfo() = default;
    ~SectionInfo() { _section_datas.clear(); }

    SectionInfo(const SectionInfo& src) : _section_datas(src._section_datas) {}

    SectionInfo& operator=(const SectionInfo& src)
    {
        if (this != &src) {
            _section_datas = src._section_datas;
        }
        return *this;
    }

    std::map<std::string, std::string> _section_datas;

    std::string operator[](const std::string& key) const
    {
        auto it = _section_datas.find(key);
        if (it == _section_datas.end()) {
            return "";
        }
        return it->second;
    }
};

class ConfigMgr {
public:
    static ConfigMgr& Inst()
    {
        static ConfigMgr cfg_mgr;
        return cfg_mgr;
    }

    ~ConfigMgr() { _config_map.clear(); }

    ConfigMgr(const ConfigMgr& src) = delete;
    ConfigMgr& operator=(const ConfigMgr& src) = delete;

    SectionInfo operator[](const std::string& section) const
    {
        auto it = _config_map.find(section);
        if (it == _config_map.end()) {
            return SectionInfo();
        }
        return it->second;
    }

private:
    ConfigMgr();

    std::map<std::string, SectionInfo> _config_map;
};
