#include "ConfigMgr.h"

#include <boost/filesystem.hpp>
#include <boost/property_tree/ini_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <iostream>

ConfigMgr::ConfigMgr()
{
    boost::filesystem::path config_path = boost::filesystem::current_path() / "config.ini";
    std::cout << "Config path: " << config_path << std::endl;

    boost::property_tree::ptree pt;
    boost::property_tree::read_ini(config_path.string(), pt);

    for (const auto& section_pair : pt) {
        const std::string& section_name = section_pair.first;
        const boost::property_tree::ptree& section_tree = section_pair.second;

        std::map<std::string, std::string> section_config;
        for (const auto& key_value_pair : section_tree) {
            section_config[key_value_pair.first] =
                key_value_pair.second.get_value<std::string>();
        }

        SectionInfo section_info;
        section_info._section_datas = std::move(section_config);
        _config_map[section_name] = std::move(section_info);
    }

    for (const auto& section_entry : _config_map) {
        std::cout << "[" << section_entry.first << "]" << std::endl;
        for (const auto& key_value_pair : section_entry.second._section_datas) {
            std::cout << key_value_pair.first << "=" << key_value_pair.second << std::endl;
        }
    }
}
