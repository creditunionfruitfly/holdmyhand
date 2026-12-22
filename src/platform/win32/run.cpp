#include "keys.hpp"
#include "score.hpp"
#include "input/review.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <cstdlib>

namespace hmh::desktop {
namespace {
std::filesystem::path profile(bool review) {
    wchar_t* folder=nullptr;
    std::size_t count=0;
    if (_wdupenv_s(&folder,&count,L"LOCALAPPDATA") || !folder) return {};
    std::filesystem::path target(folder);
    std::free(folder);
    return target / L"holdmyhand-review" / (review ? L"Arrivals-review.settings" : L"Arrivals.settings");
}

struct Host {
    Player& player;
    const std::filesystem::path data;
    ui::Menu menu;
    input::Controls control;
    Pad pad;
    std::unique_ptr<audio::StageSound> mix;
    bool exit{}, reset{}, fresh{}, changed{};

    void mute(const std::exception& e) {
        menu.muted=true;
        mix.reset();
        std::cerr << "Continuing without audio. " << e.what() << std::endl;
    }

    void save() {
        if (!changed || data.empty()) return;
        std::error_code error;
        std::filesystem::create_directories(data.parent_path(),error);
        if (error) return;
        std::ofstream out(data);
        menu.prefs.save(out);
        if (out) changed=false;
    }

    void show(Screen screen) {
        player.release();
        control.release();
        pad.vibrate({});
        if (mix) mix->stop();
        menu.show(screen);
        fresh=true;
    }

    void act(Intent what) {
        if (what==Intent::exit) exit=true;
        if (what==Intent::lap || (what==Intent::play && menu.victory())) {
            player.nextLap();
            save();
            show(Screen::running);
            return;
        }
        if (what==Intent::home || (menu.screen==Screen::won && menu.practice &&
            (what==Intent::play || what==Intent::restart || what==Intent::swap))) {
            menu.practice=false;
            menu.entry=1;
            reset=true;
            show(Screen::ready);
            if (what!=Intent::swap) return;
        }
        if (what==Intent::play || what==Intent::restart) {
            if (what==Intent::restart || menu.screen!=Screen::paused) reset=true;
            control.layout=menu.prefs.layout;
            save();
            show(Screen::running);
        }
        if (what==Intent::swap && !menu.active() && menu.screen!=Screen::paused) {
            menu.prefs.right=!menu.prefs.right;
            changed=reset=true;
            show(Screen::ready);
        }
    }

    void press(Command action,std::optional<Nav> nav) {
        if (!menu.active() && nav && (!menu.clean || *nav==Nav::back)) {
            const bool comfort=menu.panel==Panel::settings || menu.row==unsigned(ui::Row::reduce);
            act(menu.navigate(*nav));
            if (!menu.active()) {
                if (comfort) player.comfort(menu.prefs.lens);
                changed=true;
            }
            return;
        }
        if (menu.panel!=Panel::home) return;
        if (action==Command::restart) act(Intent::restart);
        else if (action==Command::swap) act(Intent::swap);
        else if (action==Command::pause) {
            if (menu.active()) { show(Screen::paused); save(); }
            else if (menu.screen==Screen::paused) act(Intent::play);
        } else if (action==Command::photo && (menu.active() || menu.screen==Screen::paused)) {
            if (menu.active()) show(Screen::paused);
            menu.clean=!menu.clean;
        } else if (action==Command::start && !menu.active()) act(Intent::play);
        else if (menu.active()) control.trigger(action);
    }

    void key(const MSG& message) {
        const auto name=code(message.wParam);
        if (name.empty()) return;
        if (message.message==WM_KEYUP) { control.key(name,false); return; }
        const bool repeat=(message.lParam & (1L<<30))!=0;
        if (repeat) return;
        if (menu.binding) {
            if (message.wParam==VK_ESCAPE) menu.binding=false;
            else if (!menu.pad() && menu.prefs.layout.key(menu.slot(),name)) {
                menu.binding=false;
                changed=true;
                control.layout=menu.prefs.layout;
            }
            return;
        }
        press(control.key(name,true),navigation(message.wParam));
    }

    void poll() {
        const auto was=menu.connected;
        menu.connected=pad.read(control);
        if (!menu.connected) {
            if (was && menu.active()) show(Screen::paused);
            return;
        }
        const auto start=control.pressed & ~pad.before;
        pad.before=control.pressed;
        for (unsigned i=0;i<start.size();++i) {
            if (!start[i]) continue;
            if (menu.binding) {
                if (menu.pad()) {
                    menu.prefs.layout.button(Command(menu.row),i);
                    control.layout=menu.prefs.layout;
                    menu.binding=false;
                    changed=true;
                } else if (i==1) menu.binding=false;
                return;
            }
            std::optional<Nav> route;
            switch (i) {
            case 0: route=Nav::accept; break;
            case 1: route=Nav::back; break;
            case 12: route=Nav::up; break;
            case 13: route=Nav::down; break;
            case 14: route=Nav::left; break;
            case 15: route=Nav::right; break;
            }
            const auto screen=menu.screen;
            press(control.button(i,menu.active()),route);
            if (screen!=menu.screen) return;
        }
    }
};
}

int paris(HWND window,Player& player,ui::PanelArt& panel,std::uint32_t seed,
          std::optional<bool> hand,bool smoke,unsigned ceiling,const std::filesystem::path& audioFolder,
          [[maybe_unused]] bool timing,bool practice) {
    constexpr bool review=!hmh::flight::enabled;
    Host host{player,smoke ? std::filesystem::path{} : profile(review)};
    auto& menu=host.menu;
    if (!host.data.empty()) {
        std::ifstream file(host.data);
        menu.prefs.read(file);
    }
    menu.finale=player.finale();
    menu.last=1+unsigned(player.finale() ? run::Route::returnDive :
        player.ice() ? run::Route::polar : player.river() ? run::Route::neva :
        player.inland() ? run::Route::australia : player.coast() ? run::Route::miami :
        player.city() ? run::Route::tokyo : player.desert() ? run::Route::sahara :
        player.journey() ? run::Route::temple : run::Route::paris);
    menu.review=review;
    if (practice && (smoke || menu.prefs.journal.canPractice(menu.last,review))) {
        menu.entry=smoke ? menu.last : menu.prefs.journal.failed;
        menu.practice=true;
    }
    if (hand) menu.prefs.right=*hand;
    host.control.layout=menu.prefs.layout;
    player.comfort(menu.prefs.lens);
    if (!smoke) {
        try { host.mix=std::make_unique<audio::StageSound>(audioFolder,player.journey(),player.desert(),player.city(),player.coast(),player.inland(),player.river(),player.ice(),player.finale()); }
        catch (const std::exception& e) { host.mute(e); }
    }
    host.reset=true;
    if (smoke) host.act(Intent::restart);
    using Clock=std::chrono::steady_clock;
    auto previous=Clock::now();
#ifdef ENGINE_STUDIO_BENCHMARK
    const auto epoch=previous;
    Timings readings;
    if (timing) readings.rows.reserve(config::lastFrame);
#endif
    while (!host.exit) {
        MSG message{};
        while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            if (message.message==WM_QUIT) { host.save(); return int(smoke); }
            if (message.message==WM_KEYUP || message.message==WM_KEYDOWN) {
                if (!smoke && GetForegroundWindow()==window) host.key(message);
                continue;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (host.exit) break;
        RECT bounds{};
        if (!GetClientRect(window,&bounds)) return 1;
        const bool hidden=IsIconic(window) || !bounds.right || !bounds.bottom;
        if (!smoke) {
            if (hidden || GetForegroundWindow()!=window) {
                if (menu.active()) host.show(Screen::paused);
                host.control.release();
            } else host.poll();
        }
        if (hidden) { WaitMessage(); previous=Clock::now(); continue; }
        const auto w=unsigned(bounds.right), h=unsigned(bounds.bottom);
        if (host.reset) player.restart(seed,menu.prefs.right,false,menu.practice,run::Route(menu.entry-1));
        const auto now=Clock::now();
        const auto dt=std::chrono::duration<double>(now-previous).count();
        previous=now;
        const auto& race=player.race();
        const auto delta=smoke ? 1./config::hz : !menu.active() || host.fresh || host.reset ? 0. : dt;
        player.play(delta,smoke ? input::demo(race) : host.control.consume(),w,h,View::eyes,host.reset);
        host.reset=host.fresh=false;
        const auto& s=race.now;
        const auto reached=menu.prefs.journal.reached;
        if (menu.active() && !smoke && menu.prefs.journal.observe(race,ui::Board(race).stage)) {
            host.changed=true;
            if (menu.prefs.journal.reached!=reached) host.save();
        }
        const bool carry=menu.active() && !smoke && menu.finale && !menu.practice &&
            s.finish==run::Finish::won && menu.prefs.journal.skip;
        if (menu.active() && !carry && s.finish!=run::Finish::live) {
            host.show(s.finish==run::Finish::won ? Screen::won : Screen::lost);
            host.save();
        }
        if (menu.active() && !smoke)
            host.pad.vibrate(audio::haptics(s.tether.tension,s.impact,menu.prefs.vibration));
        if (menu.active() && menu.prefs.audible && host.mix) {
            try { host.mix->update(player.mix(),menu.prefs); }
            catch (const std::exception& e) { host.mute(e); }
        }
        player.composite(panel,menu,ceiling);
        if (carry) host.act(Intent::lap);
#ifdef ENGINE_STUDIO_BENCHMARK
        // Read after the composite so the scaled scene and full-window
        // HUD contribute to the same sample. Keep console IO off the run.
        if (timing) {
            auto gpu=player.stamps();
            readings.rows.push_back({s.course,std::chrono::duration<double,std::milli>(now-epoch).count(),
                                     gpu,player.cpuTimes().ms});
        }
#endif
        if (smoke && s.finish!=run::Finish::live) {
#ifdef ENGINE_STUDIO_BENCHMARK
            if (timing) {
                std::cout << (race.finale() ? "Home" : race.ice ? "Antarctica" : race.river ? "St. Petersburg" : race.inland ? "Australia" : race.coast ? "Miami Beach" : race.city ? "Tokyo" : race.desert ? "Sahara" : race.journey ? "Journey" : "Paris") << " window=" << w << 'x' << h << '\n';
                readings.print();
            }
#endif
            std::cout << (race.finale() ? "Home" : race.ice ? "Antarctica" : race.river ? "St. Petersburg" : race.inland ? "Australia" : race.coast ? "Miami Beach" : race.city ? "Tokyo" : race.desert ? "Sahara" : race.journey ? "Journey" : "Paris") << " complete ticks=" << s.tick << " passed=" << s.next-race.firstGate() << " hearts=" << s.hearts
                      << " score=" << s.score << " hand=" << (menu.prefs.right?"right":"left") << std::endl;
            return int(s.finish!=run::Finish::won || s.hearts!=run::rules::hearts || player.tracing());
        }
    }
    host.save();
    return 0;
}
} // namespace hmh::desktop
