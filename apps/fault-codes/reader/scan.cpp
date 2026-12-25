// SPDX-License-Identifier: GPL-3.0-only
// read the faults of the car's control units one after another, or clear those of one
#include "apps/fault-codes/reader/scan.hpp"
#include "apps/fault-codes/reader/hsfz.hpp"
#include "apps/fault-codes/reader/most_transport.hpp"
#include <string.h>

namespace faults {
namespace {

// a full search waits this long for an address that may not exist
const unsigned kSearchMs = 1000;

class Scan {
public:
    Scan(const Paths& paths, const Operation& op, const std::string& folder, Millis started_ms, Millis deadline_ms)
        : paths_(paths), op_(op), folder_(folder), started_ms_(started_ms), deadline_ms_(deadline_ms), next_ms_(0),
          end_("done"), done_(0), total_(0), link_(true) {}

    std::string run() {
        if (op_.clear() && !clearable(op_.unit)) return op_.header() + "end failed unit\n";
        if (op_.clear()) clear();
        else read();
        if (nowMs() >= deadline_ms_) end_ = "failed timeout";
        const Texts texts(folder_ + "/dtc-texts.txt", readings_, deadline_ms_ + kSpareMs / 2);
        std::string record = op_.header() + cleared_;
        for (size_t i = 0; i < readings_.size(); ++i) record += unitRecord(readings_[i], texts);
        return record + "end " + end_ + "\n";
    }

private:
    template <class Transport> Reply ask(Transport& transport, const Request& request, const char* step) {
        sleepUntil(std::min(deadline_ms_, next_ms_));
        const Millis asked_ms = nowMs();
        const bool clearing = request.service() == kClear;
        if (clearing && clearLate(started_ms_, asked_ms)) return Reply(kLate);
        if (asked_ms < 0 || asked_ms >= deadline_ms_) return Reply(clearing ? kLink : kNoReply);
        progress(paths_.progress, op_, request.unit, step, done_, total_);
        const Reply reply = transport.ask(request, deadline_ms_, started_ms_);
        next_ms_ = nowMs() + kSpacingMs;
        logReply(paths_.log, op_, request.unit, request.service(), asked_ms, reply);
        if (reply.state == kLink && request.unit != kHead) link_ = false;
        return reply;
    }

    // The faults come first, so a unit that is not there costs one wait. A refusal by the head unit's own routine
    // names no unit and may belong to the question before, so it counts as no answer.
    template <class Transport> bool unit(Transport& transport, unsigned address, unsigned wait_ms, bool quiet) {
        Reply reply = ask(transport, Request(kRead, address, wait_ms), op_.clear() ? "rereading" : "reading");
        // after a clear that went out, the old reading is no longer true
        if (!link_ && !op_.clear()) return false;
        if (reply.state == kLink) reply.state = kNoReply;
        if (reply.state == kRoutineRefused) reply.state = kNoReply;
        const bool answered = reply.state == kOk || reply.state == kRefused || reply.state == kIncomplete;
        if (answered) {
            const Reply identity = ask(transport, Request(kIdentify, address), "identifying");
            memcpy(reply.variant, identity.variant, sizeof reply.variant);
        }
        if (answered || !quiet) readings_.push_back(Reading(address, reply));
        return answered;
    }

    // dsi keeps the registered client and its callbacks until the process ends
    Tunnel* open(Millis until_ms) {
        bool busy = false;
        const Millis lock_ms = std::min(until_ms, nowMs() + kLockWaitMs);
        if (lockReader(paths_.lock, lock_ms, busy, &op_, paths_.progress) < 0) {
            end_ = busy ? "busy" : "failed link";
            return NULL;
        }
        static Tunnel tunnel;
        if (tunnel.open(until_ms)) return &tunnel;
        end_ = "failed link";
        return NULL;
    }

    void read() {
        Hsfz local;
        unit(local, kHead, kReplyMs, false);
        Tunnel* tunnel = nowMs() < deadline_ms_ ? open(deadline_ms_) : NULL;
        if (!tunnel) return;
        const std::string file = folder_ + "/units";
        Units listed = op_.search() ? Units() : loadUnits(file);
        const bool known = !listed.empty();
        if (!known) listed = gatewayUnits(*tunnel);
        // without a list, and when the driver wants to be thorough, every address is asked
        const size_t expected = listed.size();
        if (op_.search() || listed.empty()) addUnits(listed, everyAddress());
        total_ = unsigned(listed.size());
        Units found;
        for (size_t i = 0; i < listed.size() && link_ && nowMs() < deadline_ms_; ++i, ++done_) {
            const bool hoped = i >= expected;
            if (listed[i] != kHead && unit(*tunnel, listed[i], hoped ? kSearchMs : unsigned(kReplyMs), hoped))
                found.push_back(listed[i]);
        }
        // a list cut short would hide the faults of the units missing from it
        if (!link_) end_ = "failed link";
        else if (!known && found.size() > 1 && nowMs() < deadline_ms_) {
            addUnits(found, Units(1, kHead));
            saveUnits(file, found);
        }
    }

    Units gatewayUnits(Tunnel& tunnel) {
        const Reply reply = ask(tunnel, Request(kUnits, kGateway), "listing");
        if (reply.state != kOk) return Units();
        Units units(1, kEngine);
        addUnits(units, Units(reply.units.begin(), reply.units.end()));
        return units;
    }

    template <class Transport> void clearWith(Transport& transport) {
        const Reply reply = ask(transport, Request(kClear, op_.unit), "clearing");
        cleared_ = clearRecord(op_.unit, reply);
        // nothing was sent, so what the page knows of the unit still stands
        if (reply.state != kLink && reply.state != kLate) unit(transport, op_.unit, kReplyMs, false);
    }

    void clear() {
        if (op_.unit == kHead) {
            Hsfz local;
            return clearWith(local);
        }
        Tunnel* tunnel = clearLate(started_ms_, nowMs()) ? NULL
                         : open(std::min(deadline_ms_, started_ms_ + kClearSendMs + 1));
        if (tunnel) return clearWith(*tunnel);
        const State state = end_ == "busy" ? kBusy : clearLate(started_ms_, nowMs()) ? kLate : kLink;
        cleared_ = clearRecord(op_.unit, Reply(state));
        end_ = "done";
    }

    const Paths& paths_;
    const Operation& op_;
    const std::string& folder_;
    Millis started_ms_, deadline_ms_, next_ms_;
    std::string end_, cleared_;
    unsigned done_, total_;
    bool link_;
    Readings readings_;
};

}

std::string scan(const Paths& paths, const Operation& op, const std::string& folder,
                 Millis started_ms, Millis deadline_ms) {
    Scan operation(paths, op, folder, started_ms, deadline_ms);
    return operation.run();
}

}
