#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MeuMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        static bool jaExibiu = false;
        if (!jaExibiu) {
            jaExibiu = true;

            Notification::create(
                "Notificação Simples carregada!",
                NotificationIcon::Success
            )->show();
        }

        return true;
    }
};
