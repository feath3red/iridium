#pragma once

// Persistent, strongly-typed options.
//
// Every option is a global object that registers itself in a registry on
// construction. Values are cached in memory (hooks read them every frame) and
// written through to Mod::get()->setSavedValue on change, so they survive
// restarts. Profiles serialize the whole registry to JSON.

#include <Geode/loader/Mod.hpp>
#include <cocos2d.h>
#include <matjson.hpp>

#include <functional>
#include <string>
#include <vector>

namespace iri {

    class OptBase {
    public:
        explicit OptBase(std::string id);
        virtual ~OptBase() = default;

        std::string const& id() const { return m_id; }

        virtual matjson::Value toJson() const = 0;
        virtual void fromJson(matjson::Value const& value) = 0;
        virtual void reset() = 0;
        virtual void load() = 0;

        // When true the option is not part of profiles (e.g. window positions).
        bool m_excludeFromProfiles = false;

    protected:
        std::string m_id;
    };

    std::vector<OptBase*>& optionRegistry();

    // Called after any option changes. Used by the UI/status indicator.
    void notifyOptionChanged(OptBase* opt);
    void addOptionListener(std::function<void(OptBase*)> listener);

    template <class T>
    class Opt : public OptBase {
    public:
        Opt(std::string id, T def) : OptBase(std::move(id)), m_default(def), m_value(def) {}

        T const& get() const { return m_value; }
        T const& def() const { return m_default; }
        operator T const&() const { return m_value; }

        void set(T const& value) {
            m_value = value;
            geode::Mod::get()->setSavedValue<T>(m_id, value);
            notifyOptionChanged(this);
        }

        matjson::Value toJson() const override { return matjson::Value(m_value); }
        void fromJson(matjson::Value const& value) override {
            if (auto res = value.as<T>()) this->set(res.unwrap());
        }
        void reset() override { this->set(m_default); }
        void load() override { m_value = geode::Mod::get()->getSavedValue<T>(m_id, m_default); }

    private:
        T m_default;
        T m_value;
    };

    using OptBool = Opt<bool>;
    using OptFloat = Opt<float>;
    using OptInt = Opt<int>;
    using OptString = Opt<std::string>;

    // Colors are stored as 0xRRGGBB integers.
    class OptColor : public OptBase {
    public:
        OptColor(std::string id, cocos2d::ccColor3B def);

        cocos2d::ccColor3B const& get() const { return m_value; }
        void set(cocos2d::ccColor3B const& value);

        matjson::Value toJson() const override;
        void fromJson(matjson::Value const& value) override;
        void reset() override { this->set(m_default); }
        void load() override;

    private:
        cocos2d::ccColor3B m_default;
        cocos2d::ccColor3B m_value;
    };

    void loadAllOptions();
    void resetAllOptions();
    matjson::Value serializeOptions();
    void applyOptions(matjson::Value const& json);
}
