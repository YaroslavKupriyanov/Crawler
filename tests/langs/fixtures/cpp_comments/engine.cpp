#include "engine.hpp"

/* Old version, kept for reference:
class Legacy {
    void run() {
    }
};
*/

const char* MARK = "/*";

class Engine {
public:
    void start() {
        running_ = true;
    }
};

int Engine::speed() const {
    return 1;
}
