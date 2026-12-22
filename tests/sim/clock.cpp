#include "audio/clock.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <cmath>
using namespace hmh::audio;

namespace {
void require(bool test, const char* message) {
    if (!test)
        throw std::runtime_error(message);
}

void validate(const Clock& clock) {
    unsigned position = 0, number = 0;
    for (const auto& bar : clock.sequence()) {
        require(bar.first == position && bar.first < bar.end, "missed a sample");
        require(bar.number == number % bars, "musical phrase restarted");
        require(&bar == &clock.at(bar.first) && &bar == &clock.at(bar.end - 1), "seek to bar");
        require(bar.offset() + bar.end - bar.first <= tiers[bar.tier%paceCount].bar * bars, "overread");
        require(bar.former() + overlap <= tiers[bar.previous%paceCount].bar * bars, "overread on switch");
        position = bar.end;
        ++number;
    }
    require(position == clock.limit(), "missing last bar");
}
} // namespace

int main() try {
    for (unsigned i = 0; i < std::size(tiers); ++i) {
        Clock clock(i);
        validate(clock);
        const auto first = tiers[i].bar;
        const auto next = (i + 1) % std::size(tiers);
        // The last sample that can change the next bar, then a late request.
        require(clock.request(next, first) == first && clock.at(first).change(), "late switch");
        const auto boundary = first + tiers[next].bar;
        require(clock.request(i, first + 1) == boundary, "replaced queued audio");
        require(clock.at(boundary).former() == 2 * tiers[next].bar, "wrong outgoing bar");
        require(clock.at(boundary).offset() == 2 * tiers[i].bar, "wrong incoming bar");
        validate(clock);
        const auto tail = clock.sequence().back();
        require(clock.request(next, tail.first + 1) == duration, "changed trailing partial bar");
        validate(clock);
        try {
            (void)clock.at(duration);
            return 2;
        } catch (const std::out_of_range&) {
        }
    }
    // Simulate the XAudio2 queue. Seek into the final sample of
    // a bar, change tempo after submission and miss an output poll.
    Stream stream;
    const auto bar = tiers[takeTier].bar;
    const auto faster = unsigned(std::size(tiers) - 1);
    const unsigned seek = bar - 1;
    stream.seek(seek, takeTier);
    unsigned submitted = seek;
    auto send = [&](const Bar& b, unsigned start) {
        require(start == submitted && b.first <= start && start < b.end, "queue gap or overlap");
        submitted = b.end;
    };
    stream.fill(seek, takeTier, send);
    require(submitted == 2 * bar, "missing bar after seek");
    stream.fill(bar, faster, send);
    require(submitted == 2 * bar, "mutated submitted sample range");
    stream.fill(2 * bar - 1, faster, send);
    require(submitted == 2 * bar + tiers[faster].bar, "late queue change");
    submitted += lookahead;
    stream.fill(submitted, faster, send);
    require(submitted == 2 * bar + 2 * tiers[faster].bar, "late pump changed musical time");
    stream.seek(duration - 1, takeTier);
    submitted = duration - 1;
    stream.fill(submitted, takeTier, send);
    require(submitted == duration, "missing last sample");
    Clock clock;
    // Feed an irregular audio clock with stalls longer than lookahead.
    // A delayed poll must never drag a downbeat to the update time.
    unsigned requests = 0;
    for (unsigned t = 0; t < duration; t += lookahead * (1 + requests % 3) + 1) {
        auto target = t + lookahead;
        auto start = clock.request(++requests % std::size(tiers), target);
        require(start >= target || start == duration, "request crossed lookahead");
        validate(clock);
    }
    for (unsigned old=0;old<paceCount;++old) for (unsigned next=0;next<paceCount;++next) {
        Clock both(old,true);
        const auto start=both.request(paceCount+next,duration);
        const auto entering=both.at(start);
        require(start>=duration && entering.crossing(),"missed the second stage");
        require(entering.fade()==tiers[next].bar && entering.outgoing()==next,"wrong crossfade");
        require(entering.end<=journeyLength && both.limit()==journeyLength,"wrong length");
        validate(both);
        Stream stream(true);
        stream.seek(0,old);
        unsigned point{};
        auto fill=[&](const Bar& bar,unsigned from) {
            require(from==point,"wrong resumed position");
            if (from==start || from==start+entering.fade()/2)
                require(bar.crossing() && bar.first==start && bar.number==entering.number,"lost fade on resume");
            point=bar.end;
        };
        stream.fill(0,old,fill);
        point=start-lookahead;
        stream.fill(start-lookahead,paceCount+next,fill);
        stream.fill(start,paceCount+next,fill);
        point=start+entering.fade()/2;
        stream.seek(point,paceCount+next);
        stream.fill(point,paceCount+next,fill);
    }
    for(unsigned previous=0;previous<paceCount;++previous) for(unsigned next=0;next<paceCount;++next) {
        Clock full(previous,true,true);
        const auto first=full.request(previous+paceCount,duration);
        const auto second=full.request(next+2*paceCount,duration*2);
        const auto bar=full.at(second);
        require(full.limit()==roadLength && second>first && bar.crossing(),"missing Salt Road");
        require(bar.previous==paceCount+previous && bar.outgoing()==paceCount+next,"lost the lock");
        require(bar.fade()==tiers[next].bar && bar.end<=roadLength,"wrong handoff length");
        validate(full);

        Stream stream(true,true);
        stream.seek(first,previous+paceCount);
        unsigned sent=0;
        auto emit=[&](const Bar& item,unsigned from) {
            if (from<second) {
                require(from==second-lookahead && item.end==second && item.tier==previous+paceCount,
                        "overwrote the end of the temple bar");
                return;
            }
            require(item.crossing() && item.first==second && item.number==bar.number,"new phase on seek");
            require(from==second+(sent ? item.fade()/2 : 0),"lost position on resume");
            ++sent;
        };
        stream.fill(second-lookahead,2*paceCount+next,emit);
        stream.fill(second,2*paceCount+next,emit);
        const auto half=second+bar.fade()/2;
        stream.seek(half,2*paceCount+next);
        stream.fill(half,2*paceCount+next,emit);
        require(sent==2,"omitted crossing");

        Clock city(previous,true,true,true);
        city.request(previous+paceCount,duration);
        city.request(previous+paceCount*2,duration*2);
        const auto third=city.request(next+paceCount*3,duration*3);
        const auto slide=city.at(third);
        require(city.limit()==cityLength && third>second && slide.crossing(),"no city handoff");
        require(slide.previous==paceCount*2+previous && slide.outgoing()==paceCount*2+next,
                "missing final desert bar");
        require(slide.fade()==tiers[next].bar && slide.end<=cityLength,"Tokyo fade");
        require(city.at(cityLength-1).tier==next+paceCount*3,"lost the last bar");
        validate(city);
        Stream district(true,true,true);
        district.seek(0,previous+paceCount*2);
        district.fill(third-lookahead,next+paceCount*3,[](const Bar&,unsigned){});
        const auto resume=third+slide.fade()/2;
        district.seek(resume,next+3*paceCount);
        bool found=false;
        district.fill(resume,next+3*paceCount,[&](const Bar& b,unsigned p){
            if(p==resume) found=b.first==third && b.crossing();
        });
        require(found,"resumed on a different bar");
        // Keep one clock and queue alive per handoff. Stacking a full
        // timeline for every place at once exceeds the WebAssembly stack.
        constexpr unsigned lengths[]{coastLength,creekLength,pierLength,shelfLength,
                                     flightLength,flightLength,flightLength};
        constexpr unsigned tokyo=3;
        static_assert(std::size(lengths)+tokyo+1==arrangements);
        auto earlier=third;
        for (unsigned i=0;i<std::size(lengths);++i) {
            const auto from=tokyo+i;
            const auto outgoing=previous+from*paceCount;
            const auto target=next+(from+1)*paceCount;
            const auto pickup=next+from*paceCount;
            const auto limit=lengths[i];
            const bool australia=i>=1, neva=i>=2, ice=i>=3, flight=i>=4;
            Clock route(outgoing,true,true,true,true,australia,neva,ice,flight);
            const auto at=route.request(target,duration*(from+1));
            const auto change=route.at(at);
            require(route.limit()==limit && at>earlier && change.crossing(),"missing handoff");
            require(change.previous==outgoing && change.outgoing()==pickup,"lost previous score");
            require(change.fade()==tiers[next].bar && change.end<=limit,"incomplete crossfade");
            require(route.at(limit-1).tier==target,"wrong final score");
            validate(route);
            Stream queue(true,true,true,true,australia,neva,ice,flight);
            queue.seek(0,outgoing);
            queue.fill(at-lookahead,target,[](const Bar&,unsigned){});
            const auto paused=at+change.fade()/2;
            queue.seek(paused,target);
            found=false;
            queue.fill(paused,target,[&](const Bar& b,unsigned p){
                if (p==paused) found=b.first==at && b.crossing() && b.number==change.number &&
                                    b.previous==outgoing && b.tier==target;
            });
            require(found,"lost the crossfade after a pause");
            earlier=at;
        }
        stream.seek(0,previous);
        stream.fill(0,previous,[&](const Bar& item,unsigned from){
            require(!from && !item.crossing() && item.tier==previous && !item.number,"failed reset");
        });
    }
    // One glissando knot, then a constant rate. Test every possible
    // position of a mid-cue seek against a direct trapezoid integral.
    Voice voice{
        Sound::skid,
        0,
        {{{1, 0, 0}, 1, 1, 0}, {{0, 1, 0}, 0, .5f, stride * .75f}, {{0, 0, 1}, 1, .5f, stride * 1.25f}}};
    double total = 0;
    float previous = 1;
    for (unsigned i = 0; i <= 2 * stride; ++i) {
        const auto point = read(voice, i);
        if (i)
            total += (point.ratio + previous) * .5;
        require(std::abs(total - point.cursor) < std::numeric_limits<float>::epsilon() * stride * 2,
                "seek drift");
        previous = point.ratio;
    }
    std::cout << requests << " score requests at " << rate << " Hz\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
