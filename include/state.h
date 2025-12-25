#ifndef STATE_H_
#define STATE_H_
#include "suan_png.h"
#include "pxl.h"
#include <vector>

class State {
private:
    struct Node {
        int x, y;
        long long industry;
        std::vector<int> adj;
        int raw_id; 
    };
    std::vector<Node> nodes;

public:
    State();
    State(const State &other);
    State(State &&other);
    ~State();
    State &operator=(const State &other);
    State &operator=(State &&other);
    void parse(PNG *p);
    int solve();
};

#endif