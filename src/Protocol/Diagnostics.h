#pragma once
#include "Transport/ITransport.h"

#include <memory>

struct ThresholdResult {
    int lastPassed;      // plus grande attente qui a fonctionné
    int firstFailed;     // plus petite qui a échoué
    int measuredMin;     // ms réellement écoulées au dernier succès
};

class Diagnostics {
public:
    Diagnostics(std::shared_ptr<ITransport> transport) : _transport(transport) {}

    void measureKWP1281KeepAliveTimeout();
    void measureKWP2000KeepAliveTimeout();
    void measureSwitchWindow();
    void measureKWP2000Throughput(int samples, int vars);
    void sweepP4(int from, int to);   

private:
    std::shared_ptr<ITransport> _transport;
    template<typename Before, typename After, typename Reconnect>
    ThresholdResult measureThreshold(int lo, int hi, Before&& before, After&& after, Reconnect&& reconnect, int confirmations);
};