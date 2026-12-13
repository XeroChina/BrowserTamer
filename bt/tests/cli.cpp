#include <gtest/gtest.h>
#include <initializer_list>
#include <string>
#include <vector>
#include "cli.h"

using bt::cli::action;
using bt::cli::options;
using bt::cli::parse;

namespace {
    options p(std::initializer_list<std::string> items) {
        return parse(std::vector<std::string>(items));
    }
}

TEST(CliParse, NoArgumentsOpensConfig) {
    auto o = p({});
    EXPECT_TRUE(o.act == action::config);
    EXPECT_TRUE(o.url.empty());
}

TEST(CliParse, UrlIsOpened) {
    auto o = p({"https://example.com"});
    EXPECT_TRUE(o.act == action::open);
    EXPECT_EQ(o.url, "https://example.com");
}

TEST(CliParse, UrlWithSpacesIsJoined) {
    auto o = p({"https://example.com/a", "b"});
    EXPECT_TRUE(o.act == action::open);
    EXPECT_EQ(o.url, "https://example.com/a b");
}

TEST(CliParse, PickSwitch) {
    auto o = p({"--pick", "https://example.com"});
    EXPECT_TRUE(o.act == action::pick);
    EXPECT_EQ(o.url, "https://example.com");
}

TEST(CliParse, LegacyPick) {
    auto o = p({"pick", "https://example.com"});
    EXPECT_TRUE(o.act == action::pick);
    EXPECT_EQ(o.url, "https://example.com");
}

TEST(CliParse, PickWithoutUrlIsInvalid) {
    auto o = p({"--pick"});
    EXPECT_TRUE(o.act == action::invalid);
    EXPECT_FALSE(o.error.empty());
}

TEST(CliParse, BrowserSpecColon) {
    auto o = p({"--browser", "chrome:Default", "https://example.com"});
    EXPECT_TRUE(o.act == action::browser);
    EXPECT_EQ(o.browser, "chrome:Default");
    EXPECT_EQ(o.url, "https://example.com");
}

TEST(CliParse, BrowserSpecDot) {
    auto o = p({"--browser", "chrome.Default", "https://example.com"});
    EXPECT_TRUE(o.act == action::browser);
    EXPECT_EQ(o.browser, "chrome.Default");
}

TEST(CliParse, BrowserEqualsForm) {
    auto o = p({"--browser=chrome:Default", "https://example.com"});
    EXPECT_TRUE(o.act == action::browser);
    EXPECT_EQ(o.browser, "chrome:Default");
}

TEST(CliParse, BrowserWithoutValueIsInvalid) {
    auto o = p({"--browser"});
    EXPECT_TRUE(o.act == action::invalid);
}

TEST(CliParse, BrowserWithoutUrlIsInvalid) {
    auto o = p({"--browser", "chrome:Default"});
    EXPECT_TRUE(o.act == action::invalid);
}

TEST(CliParse, SetDefaultSwitch) {
    auto o = p({"--set-default", "chrome:Default"});
    EXPECT_TRUE(o.act == action::set_default);
    EXPECT_EQ(o.browser, "chrome:Default");
}

TEST(CliParse, LegacySetDefault) {
    auto o = p({"browser", "set", "default", "chrome.Default"});
    EXPECT_TRUE(o.act == action::set_default);
    EXPECT_EQ(o.browser, "chrome.Default");
}

TEST(CliParse, LegacyBrowserList) {
    auto o = p({"browser", "list"});
    EXPECT_TRUE(o.act == action::list);
}

TEST(CliParse, LegacyBrowserGetDefault) {
    auto o = p({"browser", "get", "default"});
    EXPECT_TRUE(o.act == action::get_default);
}

TEST(CliParse, LegacyDiscover) {
    auto o = p({"discover"});
    EXPECT_TRUE(o.act == action::discover);
}

TEST(CliParse, RegisterSwitch) {
    auto o = p({"--register"});
    EXPECT_TRUE(o.act == action::reg);
    EXPECT_TRUE(o.url.empty());
}

TEST(CliParse, RegisterRejectsPositionalArguments) {
    auto o = p({"--register", "https://example.com"});
    EXPECT_TRUE(o.act == action::invalid);
}

TEST(CliParse, ListAndGetDefaultSwitches) {
    EXPECT_TRUE(p({"--list"}).act == action::list);
    EXPECT_TRUE(p({"--get-default"}).act == action::get_default);
}

TEST(CliParse, HelpAndVersion) {
    EXPECT_TRUE(p({"--help"}).act == action::help);
    EXPECT_TRUE(p({"-h"}).act == action::help);
    EXPECT_TRUE(p({"--version"}).act == action::version);
    EXPECT_TRUE(p({"-v"}).act == action::version);
}

TEST(CliParse, UnknownSwitchIsInvalid) {
    auto o = p({"--definitely-not-an-option"});
    EXPECT_TRUE(o.act == action::invalid);
    EXPECT_FALSE(o.error.empty());
}

TEST(CliParse, DoubleDashAllowsDashUrl) {
    auto o = p({"--", "--weird-url"});
    EXPECT_TRUE(o.act == action::open);
    EXPECT_EQ(o.url, "--weird-url");
}

TEST(CliParse, ConflictingActionsAreInvalid) {
    auto o = p({"--pick", "--browser", "chrome:Default", "https://example.com"});
    EXPECT_TRUE(o.act == action::invalid);
}

TEST(CliParse, NoToastAndQuiet) {
    auto o = p({"--no-toast", "--quiet", "https://example.com"});
    EXPECT_TRUE(o.act == action::open);
    EXPECT_TRUE(o.no_toast);
    EXPECT_TRUE(o.quiet);
}

TEST(CliParse, PortableIsOrthogonal) {
    auto o = p({"--portable", "--config"});
    EXPECT_TRUE(o.portable);
    EXPECT_TRUE(o.act == action::config);
}

TEST(CliParse, ConfigRejectsPositionalArguments) {
    auto o = p({"--config", "https://example.com"});
    EXPECT_TRUE(o.act == action::invalid);
}
