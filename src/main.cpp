#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MeuMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        Notification::create(
            "Seu texto aqui",
            NotificationIcon::Success
        )->show();
        return true;
    }
};
