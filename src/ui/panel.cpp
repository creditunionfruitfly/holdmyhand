#include "panel.hpp"
#include <fstream>

namespace hmh::ui {
using namespace style;
using std::string, std::to_string;

engine::render::Scene& PanelArt::install(engine::render::Scene& scene,const std::filesystem::path& path) {
    constexpr unsigned side = columns * cell;
    std::ifstream in(path,std::ios::binary);
    std::vector<unsigned char> alpha(side*side);
    in.read(reinterpret_cast<char*>(advances.data()),sizeof(advances));
    in.read(reinterpret_cast<char*>(alpha.data()),alpha.size());
    if (!in || in.peek()!=std::char_traits<char>::eof() ||
        !std::ranges::all_of(advances,[](float n){return n>=0 && n<cell;}))
        throw std::runtime_error("Missing or invalid HUD lettering");
    engine::render::Texture atlas{"Inter",side,side,1,engine::render::Format::rgba8,{}};
    atlas.bytes.assign(4*alpha.size(),255);
    for (unsigned i=0;i<alpha.size();++i) atlas.bytes[4*i+3] = alpha[i];
    font = unsigned(scene.textures.size());
    scene.textures.push_back(std::move(atlas));
    return scene;
}

void PanelArt::box(float x, float y, float w, float h, Ink tint) {
    hud.rect(glm::vec4(x,y,w,h)*factor,tint);
}

void PanelArt::text(std::string_view s,float x,float y,float size,Ink tint,float anchor) {
    const auto scale = size/em, d = cell*scale;
    if (anchor) for (unsigned char ch : s) x -= advances[ch]*scale*anchor;
    for (unsigned char ch : s) {
        const auto w = advances[ch]*scale;
        if (ch!=' ') {
            const auto uv = glm::vec4(ch%columns,ch/columns,1,1)/float(columns);
            hud.sprite(font,glm::vec4(x+(w-d)/2,y-d/2,d,d)*factor,uv,tint);
        }
        x += w;
    }
}

namespace {
string toggle(bool enabled) { return enabled ? copy::on : copy::off; }
string key(const Menu& menu,input::Command action) {
    const auto& layout = menu.prefs.layout;
    return menu.connected ? input::buttons[layout.pad[unsigned(action)]] : input::label(layout.first(action));
}
}

void PanelArt::foyer(const Menu& m,const run::Race& race) {
    const auto& s=race.now;
    using enum input::Command;
    const bool home = m.panel==Panel::home;
    const bool buttons = m.panel==Panel::bindings;
    const auto& p = m.prefs;
    const auto w = float(home ? panelWidth : widePanel);
    const float x = style::left+indent, rightEdge = style::left+w-indent;
    box(style::left,top,w,height-2*top,dark);
    box(style::left,top,w,meter,gold);
    const auto stage=unsigned(race.origin);
    const auto location=Board(race).stage-1;
    const bool flightHelp=(m.screen==Screen::ready ? stage : location)>=unsigned(run::Route::sky) &&
        m.screen!=Screen::won;
    const auto last=unsigned(race.destination);
    const string ticketText=m.victory() ? string(copy::landing)+" / "+copy::lap+" "+to_string(race.laps+1) :
        m.screen==Screen::lost ? string(copy::arrivals[location]) :
        race.practice ? string(copy::repeatStage)+" / "+copy::arrivals[stage] :
        stage ? string(copy::startAt)+" / "+copy::arrivals[stage] :
        race.finale() ? string(copy::expedition) : string(copy::place)+" / "+(last ? copy::arrivals[last] : copy::route);
    float widthUsed=0;
    for(unsigned char glyph:ticketText) widthUsed+=advances[glyph];
    text(ticketText,x,top+line,std::min(float(small),em*(rightEdge-x)/std::max(1.f,widthUsed)),gold);
    const auto titleText=m.panel==Panel::map ? copy::startAt :
        !home ? (buttons ? copy::controls : copy::settings) :
        m.screen==Screen::ready ? copy::brand : m.screen==Screen::paused ? copy::paused :
        m.screen==Screen::won ? (race.practice ? copy::trainingClear : copy::cheer) : copy::lose;
    float advance=0;
    for(unsigned char glyph:std::string_view(titleText)) advance+=advances[glyph];
    const float fit=std::min(float(title),em*(rightEdge-x)/std::max(1.f,advance));
    text(titleText,x,top+2*line,fit,paper);
    float y = top+3*line;
    const auto selected = [&](bool yes) {
        if (yes) box(style::left,y-line/2+meter/2,w,line-meter,gold);
        return yes ? ink : paper;
    };
    const auto help = m.connected ? copy::padHelp : copy::keyHelp;
    if (m.panel==Panel::map) {
        text(m.review ? copy::review : copy::earn,x,y,small,gold);
        for (unsigned i=0;i<m.stops();++i) {
            y+=line;
            const bool allowed=p.journal.open(i+1,m.last,m.review);
            const auto color=selected(i==m.row);
            text(copy::arrivals[i],x,y,normal,allowed || i==m.row ? color : quiet);
            if (!allowed) text(copy::locked,rightEdge,y,small,color,1);
            else if (i) text(string(copy::from)+" "+copy::arrivals[i-1],rightEdge,y,small,color,1);
        }
    } else if (home) {
        const auto info = m.victory() ? string(copy::score)+"    "+to_string(s.score)+
            "      "+copy::best+"    "+to_string(p.journal.records.at(stage)) : m.screen==Screen::ready ?
            string(copy::best)+"    "+to_string(p.journal.records.at(stage)) : string(copy::score)+"    "+to_string(s.score)+
            "      "+copy::streak+"    "+to_string(s.best)+"      "+copy::closeCalls+"    "+to_string(s.narrow);
        text(info,x,y,small,paper);
        y += line;
        for(unsigned i=0; i<unsigned(Row::count); ++i) {
            const auto id = Row(i);
            if (!m.available(id)) continue;
            auto label = copy::tourRows[i];
            string value;
            switch(id) {
            case Row::run:
                if (m.screen==Screen::paused) label=copy::resume;
                else if (m.victory()) label=copy::goOn;
                else if (m.screen==Screen::won && race.practice) label=copy::endRun;
                else if (m.screen==Screen::lost && !race.practice)
                    label=stage ? copy::arrivals[stage] : copy::expedition;
                else if (m.screen!=Screen::ready) label=copy::again;
                else if (race.practice) label=copy::repeatStage;
                else if (stage) label=copy::arrivals[stage];
                value=key(m,start);
                break;
            case Row::skip: value=toggle(p.journal.skip); break;
            case Row::practice: value=copy::arrivals[p.journal.failed-1]; break;
            case Row::map: value=copy::arrivals[stage]; break;
            case Row::grip: value=string(copy::hands[p.right])+"    "+key(m,swap); break;
            case Row::retry: value=key(m,restart); break;
            case Row::sound: value=m.muted ? copy::unavailable : toggle(p.audible); break;
            case Row::reduce: value=toggle(p.reduced()); break;
            default: break;
            }
            const auto color = selected(i==m.row);
            text(label,x,y,normal,id==Row::skip && i!=m.row ? gold : color);
            text(value,rightEdge,y,normal,color,1);
            y+=line;
        }
        y+=indent;
        if (y+2*line>=height-top-line) return text(help,x,height-top-line,small,gold);
        text(key(m,left)+" / "+key(m,right)+"    "+copy::keys[0],x,y,normal,paper);
        const auto upLabel=flightHelp ? copy::flare : copy::keys[1];
        const auto lowLabel=flightHelp ? copy::dive : copy::keys[2];
        text(key(m,jump)+"    "+upLabel+"      "+key(m,slide)+"    "+lowLabel,x,y+line,normal,paper);
    } else if (buttons) {
        text(copy::action,x,y,small,gold);
        text(copy::keyboard,rightEdge-5*line,y,small,gold,.5f);
        text(copy::controller,rightEdge-line,y,small,gold,.5f);
        y += line;
        for(unsigned i=0;i<input::actions;++i) {
            const auto color = selected(i==m.row);
            const auto caption=flightHelp && i==unsigned(jump) ? copy::flare :
                flightHelp && i==unsigned(slide) ? copy::dive : input::titles[i];
            text(caption,x,y,normal,color);
            Menu cursor=m;
            cursor.row=i;
            const auto n = cursor.bindingSlots();
            for(unsigned j=0;j<n;++j) {
                cursor.column=j;
                const string name = cursor.pad() ? input::buttons[p.layout.pad[i]] :
                    input::label(p.layout.keys[cursor.slot()]);
                const float centre = rightEdge-(n-1-j)*2*line-line;
                if (i==m.row && j==m.column) {
                    box(centre-line,y-line/2+meter,2*line,line-2*meter,ink);
                    text(name,centre,y,small,m.binding?gold:paper,.5f);
                } else text(name,centre,y,small,color,.5f);
            }
            y+=line;
        }
        if (m.binding) text(m.pad()?copy::capture:copy::listen,x,y+indent,normal,gold);
    } else {
        y+=meter;
        for (unsigned i=0; i<unsigned(Setting::count); ++i) {
            const auto id=Setting(i);
            const auto v=p.value(id);
            const auto value=id==Setting::fov ? to_string(int(v))+" deg" :
                id==Setting::fringe || id==Setting::shutter || id==Setting::celebrate ? toggle(v!=0) :
                to_string(int(std::lround(v*100)))+"%";
            const auto color=selected(i==m.row);
            text(copy::settingsList[i],x,y,normal,color);
            text(value,rightEdge,y,normal,color,1);
            y+=line;
        }
        text(copy::change,x,y,small,paper);
    }
    text(help,x,height-top-line,small,gold);
}

void PanelArt::action(const run::Race& race) {
    const auto& s=race.now;
    const auto b=Board(race);
    const float end=width-left;
    const float y=top+line/2;
    const auto count=b.count;
    const float route=(bullet+meter)*run::Race::boundary;
    const float segment=route/count;
    // Leave two parts of colour to one of air on a crowded strip.
    const float gap=std::min(float(meter),segment/3);
    box(left,top,route,line+line/2,dark);
    text(string(copy::lives)+"    "+to_string(s.hearts),left+indent,y,normal,danger);
    text(string(copy::chaos)+"   x"+to_string(s.multiplier()),left+route-indent,y,normal,gold,1);
    box(left,top+line+meter,route,meter,quiet);
    box(left,top+line+meter,route*float(s.meter()),meter,gold);
    box((width-route)/2-indent,top,route+2*indent,line+line/2,dark);
    const auto where=race.finale() && distanceAt(s.course)>=flight::acting::plant ? copy::place : copy::arrivals[b.stage-1];
    text(string(where)+"     "+to_string(b.passed)+" / "+to_string(count),width/2,y,normal,paper,.5f);
    for (unsigned i=0;i<count;++i)
        box((width-route+gap)/2+i*segment,top+line+meter,segment-gap,meter,
            s.mark(race.firstGate()+i).result==run::Result::hit ? danger : i<b.passed ? gold : quiet);
    box(end-route,top,route,line+line/2,dark);
    text(copy::score,end-route+indent,y,small,gold);
    text(to_string(s.score),end-indent,y,large,paper,1);
    if (b.age<config::hz*config::maxFrame && *copy::awards[unsigned(b.award)])
        text(copy::awards[unsigned(b.award)],end,top+2*line,normal,paper,1);
    if (!b.visible) return;
    const auto task=race.cue(s.next);
    const bool trick=task==run::Cue::jump || task==run::Cue::slide;
    const bool go=b.ready && !b.positioned;
    const auto action=s.next>=run::Race::sky && trick ? (task==run::Cue::jump ? copy::flare : copy::dive) :
        copy::commands[b.cue];
    const auto command = task==run::Cue::pass ? copy::pass : b.positioned ? copy::steady :
        trick && !go ? copy::early : action;
    if (b.prop>=std::size(copy::props)) throw std::logic_error("Missing obstacle name");
    const auto tag = string(copy::props[b.prop])+(trick && !go ? string("   /   ")+action : "");
    const float x=end-cueWidth, base=height-footer, h=2*line+indent;
    box(x,base-h,cueWidth,h,go?gold:dark);
    box(x,base-meter,cueWidth*float(b.approach),meter,go?rust:gold);
    text(tag,x+indent,base-h+indent,small,go?rust:gold);
    text(command,x+indent,base-h+line+indent/2,large,go?ink:b.positioned?clear:paper);
    if (!trick && task!=run::Cue::pass) {
        const auto at=[&](double u){ return x+indent+float((u+1)/2)*(cueWidth-2*indent); };
        const auto railY=base-indent;
        box(at(-1),railY,at(1)-at(-1),railSize,danger);
        box(at(b.safeLow),railY,at(b.safeHigh)-at(b.safeLow),railSize,rail);
        box(at(b.line)-meter/2,railY-railSize,meter,3*railSize,go?ink:paper);
    }
}

const engine::gpu::Hud& PanelArt::draw(const Menu& menu,const run::Race& race,unsigned w,unsigned h,bool feed) {
    hud.clear();
    if (feed) hud.target(0,{0,0,float(w),float(h)});
    if (menu.clean || !w || !h) return hud;
    factor=std::min(float(w)/config::width,float(h)/config::height);
    width=w/factor;
    height=h/factor;
    if (menu.active()) action(race); else foyer(menu,race);
    return hud;
}
} // namespace hmh::ui
