#include <cmath>
#include <inet/common/TimeTag_m.h>
#include "FileSenderQuic.h"

namespace simu5g {
Define_Module(FileSenderQuic);
}

using namespace inet;
using namespace omnetpp;

simu5g::FileSenderQuic::FileSenderQuic()
{
    _self_msg = nullptr;
}

simu5g::FileSenderQuic::~FileSenderQuic()
{
    cancelAndDelete(_self_msg);
}

void simu5g::FileSenderQuic::initialize(int stage)
{
    cSimpleModule::initialize(stage);

    if (stage == INITSTAGE_LOCAL)
    {
        _self_msg = new cMessage("sendTimer");
        _local_port = par("localPort");
        _dest_port = par("destPort");
        _payload_size = par("payloadSize");
        _total_frames = par("nFrames");
        _current_frame = 0;

        EV_INFO << "FileSenderQuic initialized. Total packets: " << _total_frames 
                << ", Payload: " << _payload_size << "B" << endl;
    }
    else if (stage == INITSTAGE_APPLICATION_LAYER)
    {
        const char *destAddrs = par("destAddress");
        _dest_address = L3AddressResolver().resolve(destAddrs);
        
        _socket.setOutputGate(gate("socketOut"));
        _socket.bind(_local_port);

        // QUIC: No explicit connection setup (like UDP)
        // But QUIC would send connection establishment packet here
        // For simulation, we start directly
        
        simtime_t start_time = par("startTime");
        scheduleAt(simTime() + start_time, _self_msg);
    }
}

void simu5g::FileSenderQuic::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage())
    {
        if (_current_frame < _total_frames)
        {
            sendPacket();
            simtime_t interval = par("samplingTime");
            scheduleAt(simTime() + interval, _self_msg);
        }
        else
        {
            cancelAndDelete(_self_msg);
            _self_msg = nullptr;
        }
    }
}

void simu5g::FileSenderQuic::sendPacket()
{
    Packet* packet = new Packet("FileQUIC");
    auto fileData = makeShared<FilePacket>();
    
    // QUIC packet structure (similar to UDP but with better metadata)
    fileData->setNframes(_total_frames);
    fileData->setIDframe(_current_frame++);
    fileData->setPayloadTimestamp(simTime());
    fileData->setPayloadSize(_payload_size);
    fileData->setChunkLength(B(_payload_size));
    
    packet->insertAtBack(fileData);

    // QUIC: UDP-based transmission
    _socket.sendTo(packet, _dest_address, _dest_port);
}

void simu5g::FileSenderQuic::finish()
{
    recordScalar("Total Frames Sent (QUIC)", _current_frame);
}