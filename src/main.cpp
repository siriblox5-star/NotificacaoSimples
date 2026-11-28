#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MeuMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        Notification::create(
            "Olá do NotificacaoSimples!",
            NotificationIcon::Success
        )->show();
        return true;
    }
};
