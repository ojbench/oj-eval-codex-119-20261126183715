#ifndef LINEARSCAN_HPP
#define LINEARSCAN_HPP

// Only the headers permitted by the supplied template are needed.
#include <string>
#include <vector>
#include <set>

class Location {
public:
    virtual std::string show() const = 0;
    virtual int getId() const = 0;
};

class Register : public Location {
private:
    int id;
public:
    Register(int regId) : id(regId) {}
    virtual std::string show() const {
        return "reg" + std::to_string(id);
    }
    virtual int getId() const {
        return id;
    }
};

class StackSlot : public Location {
public:
    StackSlot() {}
    virtual std::string show() const {
        return "stack";
    }
    virtual int getId() const {
        return -1;
    }
};

struct LiveInterval {
    int startpoint;
    int endpoint;
    Location* location = nullptr;
};

class LinearScanRegisterAllocator {
private:
    struct EndOrder {
        bool operator()(const LiveInterval* a, const LiveInterval* b) const {
            return a->endpoint < b->endpoint;
        }
    };

    int registerCount;
    std::vector<int> freeRegisters;
    std::set<LiveInterval*, EndOrder> active;

    void expireOldIntervals(LiveInterval& i) {
        while (!active.empty()) {
            auto first = active.begin();
            LiveInterval* old = *first;
            // Endpoints are inclusive; equality still means interference.
            if (old->endpoint >= i.startpoint) return;
            freeRegisters.push_back(old->location->getId());
            active.erase(first);
        }
    }
    void spillAtInterval(LiveInterval& i) {
        if (active.empty()) {
            i.location = new StackSlot();
            return;
        }
        auto last = active.end();
        --last;
        LiveInterval* spill = *last;
        if (spill->endpoint > i.endpoint) {
            // Transfer the location so each interval retains its own object.
            i.location = spill->location;
            spill->location = new StackSlot();
            active.erase(last);
            active.insert(&i);
        } else {
            i.location = new StackSlot();
        }
    }
public:
    LinearScanRegisterAllocator(int regNum) : registerCount(regNum) {}
    void linearScanRegisterAllocate(std::vector<LiveInterval>& intervalList) {
        active.clear();
        freeRegisters.clear();
        for (int id = registerCount; id > 0; --id) {
            freeRegisters.push_back(id - 1);
        }
        for (LiveInterval& interval : intervalList) {
            expireOldIntervals(interval);
            if (freeRegisters.empty()) {
                spillAtInterval(interval);
            } else {
                interval.location = new Register(freeRegisters.back());
                freeRegisters.pop_back();
                active.insert(&interval);
            }
        }
        active.clear();
    }
};

#endif
