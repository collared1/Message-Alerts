#include "Geode/ui/Label.hpp"
#include <Geode/Geode.hpp>
#include <arc/future/Future.hpp>
#include <asp/time/Duration.hpp>

using namespace geode::prelude;

#include <Geode/binding/GJAccountManager.hpp>
#include <Geode/binding/GJMessageThread.hpp>
#include <Geode/binding/MessageThreadsPage.hpp>
#include <Geode/binding/ThreadMessageDelegate.hpp>
#include <Geode/binding/ThreadViewPopup.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/utils/string.hpp>
#include <Geode/utils/web.hpp>
#include <arc/time/Sleep.hpp>

int newMessages = 0;

struct NewMessagesEvent : Event<NewMessagesEvent, void()> {
  using Event::Event;
};

$execute {
  auto startRequestLoop = async::spawn([]() -> arc::Future<> {
    auto GJAccountManagerContents = GJAccountManager::get();
    auto waitTime = 0;
    while (true) {
      co_await arc::sleep(asp::Duration::fromSecs(waitTime));
      waitTime = 15;
      if (GJAccountManagerContents->m_accountID == 0) {
        continue;
      }
      web::WebRequest request = web::WebRequest();

      request.userAgent("");
      auto bodyString =
          fmt::format("targetAccountID={}&secret=Wmfd2893gb7&"
                      "gjp2={}&accountID={}&notifMask=65535&"
                      "gameVersion=22&binaryVersion=55&uuid={}&dvs=8",
                      GJAccountManagerContents->m_accountID,
                      GJAccountManagerContents->m_GJP2,
                      GJAccountManagerContents->m_accountID,
                      GJAccountManagerContents->m_accountID);
      request.bodyString(bodyString);

      auto contents = co_await request.post(
          "https://www.boomlings.com/database/getGJUserInfo20.php");
      if (!contents.ok()) {
        geode::log::error("Request to CJUserInfo20 failed with code {}: {}",
                          contents.code(), contents.string());
        continue;
      }
      auto body = contents.string().unwrapOr("");
      auto parts = string::splitView(body, ":");
      if (parts.size() <= 1) {
        geode::log::error("Failed to receive web request content. Content: {}",
                          body);
        continue;
      }
      geode::log::info("Recieved request content: {}", body);
      geode::log::info("Parts: {}", parts);
      for (auto i = 0; i + 1 < parts.size(); i += 2) {
        // geode::log::info("Key: {}", parts[i]);
        if (parts[i] == "38") {
          auto messageCount = numFromString<int>(parts[i + 1]).unwrapOr(0);
          geode::log::info("New messages: {}", messageCount);
          newMessages = messageCount;
          NewMessagesEvent().send();
        }
      }
    }
    co_return;
  });
}

auto showMessagesPage() {
  auto messagesPage = MessageThreadsPage::create();
  messagesPage->show();
  return messagesPage;
}

auto buildMessagesButton(auto size, auto iconSize) {
  auto messagesButtonSprite = CircleButtonSprite::createWithSprite(
      "message-icon.png"_spr, 0.85f, CircleBaseColor::Gray, size);

  auto messagesButton = CCMenuItemExt::createSpriteExtra(
      messagesButtonSprite,
      [](CCMenuItemSpriteExtra *) { showMessagesPage(); });
  messagesButton->setID("messages-button"_spr);

  auto notificationIcon = CCSprite::create("notification-circle.png"_spr);
  notificationIcon->setAnchorPoint({1.0f, 1.0f});
  notificationIcon->setPosition(messagesButton->getContentSize());
  notificationIcon->setScale(iconSize);
  notificationIcon->setID("notification-icon"_spr);
  notificationIcon->setVisible(newMessages > 0);

  auto newMessagesContent =
      newMessages > 9 ? "9+" : fmt::format("{}", newMessages);
  auto messagesLabel = geode::Label::create(newMessagesContent, "bigFont.fnt");
  messagesLabel->setPosition(notificationIcon->getContentSize() / 2);
  messagesLabel->setScale(5);
  messagesLabel->setID("message-count-label"_spr);

  notificationIcon->addChild(messagesLabel);
  messagesButton->addChild(notificationIcon);

  messagesButton->addEventListener(
      NewMessagesEvent(), [messagesButton, messagesLabel, notificationIcon]() {
        messagesLabel->setText(
            newMessages > 9 ? "9+" : fmt::format("{}", newMessages));
        notificationIcon->setVisible(newMessages > 0);
      });

  return messagesButton;
}

class $modify(NewMenuLayer, MenuLayer) {
  bool init() {
    if (!MenuLayer::init()) {
      return false;
    }
    auto messagesButton = buildMessagesButton(CircleBaseSize::Small, 0.06);
    auto sideButtons = this->querySelector("right-side-menu");
    sideButtons->addChild(messagesButton);
    sideButtons->updateLayout();
    return true;
  }
};

class $modify(NewPauseLayer, PauseLayer) {
  void customSetup() {
    PauseLayer::customSetup();

    auto messagesButton = buildMessagesButton(CircleBaseSize::Tiny, 0.04);
    auto rightButtonMenu = this->querySelector("right-button-menu");
    rightButtonMenu->addChild(messagesButton);
    rightButtonMenu->updateLayout();
  }
};