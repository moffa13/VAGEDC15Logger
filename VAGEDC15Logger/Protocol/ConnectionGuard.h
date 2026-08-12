class ConnectionGuard {
public:
    explicit ConnectionGuard(bool& flag) : _flag(flag) {}
    ~ConnectionGuard() { if (!_ok) _flag = false; }
    void commit() { _ok = true; }
private:
    bool& _flag;
    bool _ok = false;
};
