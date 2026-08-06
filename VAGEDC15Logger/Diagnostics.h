#pragma once

#include "Transport/ITransport.h"

#include <memory>


// Diagnostics.h
class Diagnostics {
public:
    Diagnostics(std::shared_ptr<ITransport> transport) : _transport(transport) {}

    void measureKeepAliveTimeout();      // le vrai plancher, pas les 1125 approximatifs
    void measureSwitchWindow();          // la frontière 1281 / 2000
    void measureKWP2000Throughput(int samples); // Hz et ms/échantillon
    void sweepP4(int from, int to);      // trouver le P4 minimum toléré

private:
    std::shared_ptr<ITransport> _transport;
};