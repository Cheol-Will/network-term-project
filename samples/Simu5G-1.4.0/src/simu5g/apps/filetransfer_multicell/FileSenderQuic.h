#ifndef _FILESENDER_QUIC_H_
#define _FILESENDER_QUIC_H_

#include <string.h>
#include <omnetpp.h>

#include <inet/common/INETDefs.h>
#include <inet/transportlayer/contract/udp/UdpSocket.h>
#include <inet/networklayer/common/L3AddressResolver.h>

#include "FilePacket_m.h"

using namespace inet;

namespace simu5g {

class FileSenderQuic : public omnetpp::cSimpleModule
{
    inet::UdpSocket _socket;
    
    cMessage* _self_msg;
    
    int _local_port;
    int _dest_port;
    inet::L3Address _dest_address;

    unsigned int _total_frames;
    unsigned int _current_frame;
    int _payload_size;
    
  public:
    FileSenderQuic();
    virtual ~FileSenderQuic();

  protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    void initialize(int stage) override;
    void handleMessage(omnetpp::cMessage *msg) override;
    void finish() override;
    
    void sendPacket();
};

} // namespace simu5g

#endif