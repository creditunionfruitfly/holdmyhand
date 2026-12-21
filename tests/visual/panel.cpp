#include "ui/panel.hpp"
#include "input/review.hpp"
#include "../sim/journey.hpp"
#include <iostream>
#include <fstream>

using namespace hmh;
using namespace hmh::ui;
int main(int argc,char** argv) {
    if (argc<2) return 2;
    engine::render::Scene scene;
    PanelArt panel;
    panel.install(scene,std::filesystem::path(argv[1])/"lettering.pack");
    run::Race race;
    Menu menu;
    unsigned samples{};
    const auto draw = [&](std::string capture="") {
        const auto& hud = panel.draw(menu,race,config::width,config::height);
        if (hud.empty() || hud.batches()!=1) throw std::runtime_error("Missing native HUD or font");
        for (const auto& item : hud.quads()) {
            const auto& box = item.rect;
            const auto x=box.x,y=box.y,w=box.z,h=box.w;
            if (x<0 || y<0 || x+w>config::width || y+h>config::height)
                throw std::runtime_error("Native HUD extends past the window");
        }
        ++samples;
        if (!capture.empty() && argc>2) {
            std::ofstream output(std::filesystem::path(argv[2])/(capture+".bin"),std::ios::binary);
            output.exceptions(std::ios::failbit | std::ios::badbit);
            output.write(reinterpret_cast<const char*>(hud.quads().data()),hud.quads().size_bytes());
        }
    };
    draw("home");
    menu.last=run::Race::stages;
    menu.panel=Panel::map;
    menu.prefs.journal.reached=menu.last;
    draw("map");
    menu.prefs.journal.failed=menu.last;
    menu.show(Screen::lost);
    draw("retry");
    menu.finale=true;
    menu.show(Screen::won);
    draw("homecoming");
    menu.finale=false;
    menu.panel = Panel::settings;
    draw("camera");
    menu.panel = Panel::bindings;
    menu.binding = true;
    draw("bindings");
    menu.show(Screen::running);
    bool cue{};
    while (race.now.finish==run::Finish::live) {
        race.step(journey::precision(race));
        auto board = Board(race);
        if (board.visible && !cue && !board.positioned) {
            cue=true;
            draw("cue");
        } else draw();
    }
    menu.show(Screen::won);
    draw("clear");
    menu.clean=true;
    if (!panel.draw(menu,race,config::width,config::height).empty()) return 1;
    const auto& still=panel.draw(menu,race,config::width,config::height,true);
    if (still.size()!=1 || still.quads()[0].source!=engine::gpu::HudQuad::feed) return 2;
    menu.clean=false;
    if (panel.draw(menu,race,config::width,config::height,true).batches()!=2) return 3;
    for(auto route:{run::Route::temple,run::Route::sahara,run::Route::tokyo,run::Route::miami,run::Route::australia,run::Route::neva}) {
        const auto stages=unsigned(route)+1;
        run::Race trip(config::seed,route);
        menu.show(Screen::ready);
        unsigned stage=1;
        const auto verify=[&]{
            const auto& overlay=panel.draw(menu,trip,config::width,config::height);
            if (overlay.batches()!=1) throw std::runtime_error("Unexpected second HUD atlas");
            for (const auto& item : overlay.quads()) {
                const auto& r=item.rect;
                if (r.w==style::meter && r.y==style::top+style::line+style::meter && r.x>=config::width/3 && r.z<=0)
                    throw std::runtime_error("Invisible gate segment");
                if (r.x<0 || r.y<0 || r.x+r.z>config::width || r.y+r.w>config::height)
                    throw std::runtime_error("Route HUD outside window");
            }
            ++samples;
        };
        verify();
        menu.show(Screen::running);
        while (trip.now.finish==run::Finish::live) {
            trip.step(journey::clean(trip));
            auto board=Board(trip);
            if (int(board.inNeva)+int(board.inAustralia)+int(board.inMiami)+int(board.inTokyo)+int(board.inSahara)+int(board.inTemple)>1) return 4;
            const unsigned next=board.inNeva ? 7 : board.inAustralia ? 6 : board.inMiami ? 5 : board.inTokyo ? 4 : board.inSahara ? 3 : board.inTemple ? 2 : 1;
            if(next<stage || next>stage+1) return 5;
            stage=next;
            if (board.visible && board.prop>=std::size(copy::props)) return 6;
            verify();
        }
        if (stage!=stages || trip.now.finish!=run::Finish::won) return 7;
        menu.show(Screen::won);
        verify();
        if(stages>=4) {
            run::Race practice(config::seed,route);
            input::approach(practice);
            menu.show(Screen::ready);
            if(!(stages==7 ? Board(practice).inAustralia : stages==6 ? Board(practice).inMiami : stages==5 ? Board(practice).inTokyo : Board(practice).inSahara) || panel.draw(menu,practice,config::width,config::height).batches()!=1)
                return 8;
        }
    }
    std::cout << samples << " native HUD frames, single atlas batch\n";
}
