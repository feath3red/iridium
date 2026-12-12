#include "Options.hpp"

using namespace geode::prelude;

namespace iri {

    std::vector<OptBase*>& optionRegistry() {
        static std::vector<OptBase*> registry;
        return registry;
    }

    static std::vector<std::function<void(OptBase*)>>& listeners() {
        static std::vector<std::function<void(OptBase*)>> list;
        return list;
    }

    OptBase::OptBase(std::string id) : m_id(std::move(id)) {
        optionRegistry().push_back(this);
    }

    void notifyOptionChanged(OptBase* opt) {
        for (auto& listener : listeners()) listener(opt);
    }

    void addOptionListener(std::function<void(OptBase*)> listener) {
        listeners().push_back(std::move(listener));
    }

    OptColor::OptColor(std::string id, ccColor3B def) : OptBase(std::move(id)), m_default(def), m_value(def) {}

    static int packColor(ccColor3B const& c) {
        return (c.r << 16) | (c.g << 8) | c.b;
    }

    static ccColor3B unpackColor(int v) {
        return ccColor3B {
            static_cast<GLubyte>((v >> 16) & 0xFF),
            static_cast<GLubyte>((v >> 8) & 0xFF),
            static_cast<GLubyte>(v & 0xFF),
        };
    }

    void OptColor::set(ccColor3B const& value) {
        m_value = value;
        Mod::get()->setSavedValue<int>(m_id, packColor(value));
        notifyOptionChanged(this);
    }

    matjson::Value OptColor::toJson() const {
        return matjson::Value(packColor(m_value));
    }

    void OptColor::fromJson(matjson::Value const& value) {
        if (auto res = value.as<int>()) this->set(unpackColor(res.unwrap()));
    }

    void OptColor::load() {
        m_value = unpackColor(Mod::get()->getSavedValue<int>(m_id, packColor(m_default)));
    }

    void loadAllOptions() {
        for (auto* opt : optionRegistry()) opt->load();
    }

    void resetAllOptions() {
        for (auto* opt : optionRegistry()) {
            if (!opt->m_excludeFromProfiles) opt->reset();
        }
    }

    matjson::Value serializeOptions() {
        auto obj = matjson::Value::object();
        for (auto* opt : optionRegistry()) {
            if (opt->m_excludeFromProfiles) continue;
            obj[opt->id()] = opt->toJson();
        }
        return obj;
    }

    void applyOptions(matjson::Value const& json) {
        if (!json.isObject()) return;
        for (auto* opt : optionRegistry()) {
            if (opt->m_excludeFromProfiles) continue;
            if (json.contains(opt->id())) {
                opt->fromJson(json[opt->id()]);
            }
            else {
                opt->reset();
            }
        }
    }
}
