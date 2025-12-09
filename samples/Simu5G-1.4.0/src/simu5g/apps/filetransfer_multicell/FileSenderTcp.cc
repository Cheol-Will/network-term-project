#include <cmath>
#include <inet/common/TimeTag_m.h>
#include "FileSenderTcp.h"

namespace simu5g {
Define_Module(FileSenderTcp);
}

using namespace inet;
using namespace omnetpp;

simu5g::FileSenderTcp::FileSenderTcp()
{
    _self_msg = nullptr;
}

simu5g::FileSenderTcp::~FileSenderTcp()
{
    cancelAndDelete(_self_msg);
}

void simu5g::FileSenderTcp::initialize(int stage)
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
    }
    else if (stage == INITSTAGE_APPLICATION_LAYER)
    {
        const char *destAddrs = par("destAddress");
        _dest_address = L3AddressResolver().resolve(destAddrs);
        
        _socket.setOutputGate(gate("socketOut"));
        _socket.bind(_local_port);
        _socket.connect(_dest_address, _dest_port);

        simtime_t start_time = par("startTime");
        scheduleAt(simTime() + start_time, _self_msg);
    }
}

void simu5g::FileSenderTcp::handleMessage(cMessage *msg)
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
    else
    {
        _socket.processMessage(msg);
    }
}

void simu5g::FileSenderTcp::sendPacket()
{
    Packet* packet = new Packet("FileTCP");
    auto fileData = makeShared<FilePacket>();
    
    fileData->setNframes(_total_frames);
    fileData->setIDframe(_current_frame++);
    fileData->setPayloadTimestamp(simTime());
    fileData->setPayloadSize(_payload_size);
    fileData->setChunkLength(B(_payload_size));
    
    packet->insertAtBack(fileData);
    _socket.send(packet);
}

void simu5g::FileSenderTcp::finish()
{
    recordScalar("Total Frames Sent (TCP)", _current_frame);
}
