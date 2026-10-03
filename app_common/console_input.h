#include <memory>
#include <optional>

class KeyboardPoller {
public:
    KeyboardPoller();
    ~KeyboardPoller();              
    std::optional<int> poll();
private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};