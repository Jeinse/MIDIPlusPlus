#include "../MIDI++/Localization/Localization.hpp"
#include "../MIDI++/Song.hpp"
#ifdef NDEBUG
#error Compile the test executable with assertions enabled
#endif
#include <cassert>
#include <fstream>
#include <iostream>
#include <string_view>
#include <thread>

using namespace std::literals;

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string_view mode = argv[1];
    loc::initialize();
    assert(loc::tr("Not in the dictionary") == "Not in the dictionary"sv);
    assert(loc::tr(L"") == L""sv);
    assert(loc::tr(static_cast<const wchar_t*>(nullptr)) == nullptr);

    if (mode == "fallback") {
        assert(loc::tr(L"Play") == L"Play"sv);
        assert(loc::tr(L"Log", L"curve.Log") == L"Log"sv);
        assert(loc::format("[KEY] %+d semitones", 3) == "[KEY] +3 semitones");
        return 0;
    }
    if (mode == "partial") {
        assert(loc::tr(L"Play") == L"播放🎹"sv);
        for (auto key : { "Empty", "Type", "Nul", "%s", "%d", "Test", "%.1f", "%zu %%", "%s %d" })
            assert(loc::tr(key) == std::string_view(key));
        assert(loc::format(L"%d", 123) == L"123");
        return 0;
    }

    assert(mode == "full");
    const auto play = loc::tr(L"Play");
    assert(play == L"播放"sv);
    assert(loc::tr(L"Log") == L"日志"sv && loc::tr(L"Log", L"curve.Log") == L"对数"sv);
    assert(loc::format("[KEY] %+d semitones", 3) == "[移调] +3 个半音");
    assert(loc::format(L"  |  %.0f%% merged", 25.0).find(L"25%") != std::wstring::npos);
    assert(loc::format(L"Saved \"%ls\" and switched playback to it.", L"Play 100% 🎹").find(L"Play 100% 🎹") != std::wstring::npos);
    const std::string longName(3000, 'a');
    assert(loc::format("[Load] Error in %s: %s", longName.c_str(), "X").find(longName) != std::string::npos);

    std::ifstream file("expected.json");
    const auto dictionary = nlohmann::json::parse(file);
    for (const auto& [key, value] : dictionary.items())
        assert(value.get<std::string>() == loc::tr(key.c_str()));
    for (int i = 0; i < 128; ++i)
        assert(dictionary.contains(gm_name(i)));

    // Only the isolated test copy is removed, after startup.
    assert(std::filesystem::remove("bin/Localization/zh-CN.json"));
    std::vector<std::thread> readers;
    for (int t = 0; t < 4; ++t)
        readers.emplace_back([play] {
            for (int i = 0; i < 25000; ++i) {
                assert(loc::tr(L"Play") == play);
                assert(loc::tr("Pause") == "暂停"sv);
            }
        });
    for (auto& worker : readers)
        worker.join();

    auto& config = midi::Config::getInstance();
    assert(config.loadFromFile("config.json").empty());
    assert(config.hotkeys.PLAY_PAUSE_KEY == "VK_F1");
    config.ui.midiDevice = "Play";
    config.playback.customVelocityCurves.push_back({ "Log", {} });
    config.saveToFile("saved.json");
    assert(config.loadFromFile("saved.json").empty());
    assert(config.ui.midiDevice == "Play" && config.playback.customVelocityCurves[0].name == "Log");
    assert(config.key_mappings.at("FULL").at("A0") == "ctrl+1");

    std::ofstream("bad-settings.json") << R"({"UI_SETTINGS":{"opacity":42},"CUSTOM_VELOCITY_CURVES":[{"name":"Play","values":[]}]})";
    const auto warnings = config.loadFromFile("bad-settings.json");
    assert(warnings.size() == 2 && config.ui.opacity == 100);
    assert(warnings[0].find("Play") != std::string::npos && warnings[0].find("力度曲线") != std::string::npos);
    assert(warnings[1].find("UI_SETTINGS.opacity") != std::string::npos);
    assert(warnings[1].find("42") != std::string::npos && warnings[1].find("100") != std::string::npos);

    const auto song = load_song("Play.mid", {});
    assert(song->notes == 2 && song->tracks.size() == 2);
    assert(song->tracks[0].name == "Play" && song->tracks[1].name == "音轨 2");
    assert(song->tracks[0].instrument == "Acoustic Grand Piano");
    assert(song->tracks[0].notes == 1 && song->tracks[1].notes == 1);
    std::cout << dictionary.size() << " entries, concurrent reads, config and MIDI checks passed\n";
}
