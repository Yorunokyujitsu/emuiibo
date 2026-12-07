#include <tr/tr_Translation.hpp>
#include <unordered_map>
#include <fstream>
#include <tr/json.hpp>
#include <ini_funcs.hpp>
#include <global_vars.hpp>

namespace tr {

    namespace {

        constexpr auto DefaultUnknownString = "???";
        constexpr auto DefaultLanguage = "en";

        using LanguageStrings = std::unordered_map<std::string, std::string>;

        LanguageStrings g_DefaultLanguageStrings;
        LanguageStrings g_SelectedLanguageStrings;

        inline bool IsDefaultLanguage(const std::string &lang) {
            return lang == DefaultLanguage;
        }

        inline std::string MakeLanguageFilePath(const std::string &lang) {
            return "sdmc:/config/emuiibo/lang/" + lang + ".json";
        }

        bool LoadLanguageStrings(const std::string &lang, LanguageStrings &out_strs) {
            out_strs.clear();
            // The SD card stays mounted while the overlay runs (libultrahand mounts it at startup)
            try {
                const auto lang_path = MakeLanguageFilePath(lang);
                std::ifstream ifs(lang_path);
                const auto lang_json = nlohmann::json::parse(ifs);

                if(lang_json.count("strings")) {
                    for(const auto &str: lang_json["strings"]) {
                        if(str.count("key") && str.count("value")) {
                            const auto &key = str["key"].get<std::string>();
                            const auto &value = str["value"].get<std::string>();
                            out_strs[key] = value;
                        }
                    }
                }
                return true;
            }
            catch(std::exception&) {
                return false;
            }
        }

    }

    bool Load() {
        // Load default language
        if(!LoadLanguageStrings(DefaultLanguage, g_DefaultLanguageStrings)) {
            return false;
        }

        g_SelectedLanguageStrings.clear();

        // Use Ultrahand's selected language; English is the fallback.
        const auto configured_lang = ult::parseValueFromIniSection(
            ult::ULTRAHAND_CONFIG_INI_PATH, ult::ULTRAHAND_PROJECT_NAME, ult::DEFAULT_LANG_STR);
        if(!configured_lang.empty() && !IsDefaultLanguage(configured_lang)) {
            if(!LoadLanguageStrings(configured_lang, g_SelectedLanguageStrings)) {
                g_SelectedLanguageStrings.clear();
            }
        }

        return true;
    }

    std::string Translate(const std::string &key) {
        if(g_SelectedLanguageStrings.count(key)) {
            return g_SelectedLanguageStrings.at(key);
        }
        else if(g_DefaultLanguageStrings.count(key)) {
            return g_DefaultLanguageStrings.at(key);
        }
        else {
            return DefaultUnknownString;
        }
    }

}