#ifndef _FILERECEIVERTCP_H_
#define _FILERECEIVERTCP_H_

#include <string.h>
#include <omnetpp.h>
#include <fstream>
#include <sstream>
#include <set>

#include <inet/common/INETDefs.h>
#include <inet/transportlayer/contract/tcp/TcpSocket.h>
#include <inet/common/packet/Packet.h>

#include "FilePacket_m.h"

#define WINDOW_SIZE 0.1

using namespace inet;
using namespace omnetpp;
using namespace std;

namespace simu5g {

class FileReceiverTcp : public omnetpp::cSimpleModule, public TcpSocket::ICallback
{
    inet::TcpSocket socket;
    
    unsigned long _rx_count;
    unsigned long _rx_byte_sum_window;
    
    unsigned long _tx_seq_id;
    unsigned long _rx_seq_id;
    unsigned long _loss_seq_id_cnt;
    
    std::set<unsigned long> _received_seqs;
    
    SimTime _time_delay_sum;
    SimTime _time_packet_last;
    SimTime _time_last_inst_tp_cal;
    SimTime _time_window_size;
    
    std::ofstream _result_csv;
    std::stringstream _temp_str;
    unsigned int _temp_str_counter;
    
  protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    void initialize(int stage) override;
    void handleMessage(omnetpp::cMessage *msg) override;
    void finish() override;
    
    virtual void socketDataArrived(TcpSocket *socket, Packet *packet, bool urgent) override;
    virtual void socketAvailable(TcpSocket *socket, TcpAvailableInfo *availableInfo) override;
    virtual void socketEstablished(TcpSocket *socket) override;
    virtual void socketPeerClosed(TcpSocket *socket) override;
    virtual void socketClosed(TcpSocket *socket) override;
    virtual void socketFailure(TcpSocket *socket, int code) override;
    virtual void socketStatusArrived(TcpSocket *socket, TcpStatusInfo *status) override;
    virtual void socketDeleted(TcpSocket *socket) override;
    
    void processPacket(Packet *packet);
};

}

#endif
