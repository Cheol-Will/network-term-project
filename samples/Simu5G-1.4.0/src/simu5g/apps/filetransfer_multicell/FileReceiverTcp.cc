#include "FileReceiverTcp.h"
#include <limits>
#include <iomanip>

namespace simu5g {
Define_Module(FileReceiverTcp);
}

using namespace inet;
using namespace omnetpp;
using namespace std;

void simu5g::FileReceiverTcp::initialize(int stage)
{
    cSimpleModule::initialize(stage);

    if (stage == INITSTAGE_LOCAL)
    {
        _rx_count = 0;
        _rx_byte_sum_window = 0;
        _tx_seq_id = 0;
        _rx_seq_id = 0;
        _loss_seq_id_cnt = 0;
        _received_seqs.clear();
        
        _time_delay_sum = SIMTIME_ZERO;
        _time_packet_last = SIMTIME_ZERO;
        _time_last_inst_tp_cal = SIMTIME_ZERO;
        _time_window_size = WINDOW_SIZE;
        
        _temp_str.str("");
        _temp_str.clear();
        _temp_str_counter = 0;

        stringstream fileName;
        int ueIndex = getParentModule()->getIndex();
        std::ostringstream ueStr;
        ueStr << std::setw(2) << std::setfill('0') << ueIndex;
        int runNumber = getEnvir()->getConfigEx()->getActiveRunNumber();
        std::ostringstream runStr;
        runStr << std::setw(2) << std::setfill('0') << runNumber;

        fileName << "results/tcp_run" << runStr.str() << "_ue" << ueStr.str() << "_stats.csv";
        
        _result_csv.open(fileName.str());
        if (_result_csv.is_open())
        {
            _result_csv << "Time,Rx_ID,Rx_Delay,Rx_Gap,Inst_Tp,LossRate\n";
        }
    }
    else if (stage == INITSTAGE_APPLICATION_LAYER)
    {
        int port = par("localPort");
        if (port != -1)
        {
            socket.setOutputGate(gate("socketOut"));
            socket.setCallback(this);
            socket.bind(port);
            socket.listen();
        }
    }
}

void simu5g::FileReceiverTcp::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage())
    {
        delete msg;
        return;
    }
    socket.processMessage(msg);
}

void simu5g::FileReceiverTcp::socketDataArrived(TcpSocket *sock, Packet *packet, bool urgent)
{
    processPacket(packet);
}

void simu5g::FileReceiverTcp::processPacket(Packet *packet)
{
    try {
        auto fileHeader = packet->peekAtFront<FilePacket>();
        if (!fileHeader) {
            delete packet;
            return;
        }
        
        unsigned long current_seq = fileHeader->getIDframe();
        
        _received_seqs.insert(current_seq);
        
        if (current_seq > _tx_seq_id)
            _tx_seq_id = current_seq;

        _rx_count++;

        if (simTime() > getSimulation()->getWarmupPeriod())
        {
            SimTime rx_time = simTime();
            int rx_data_size = fileHeader->getPayloadSize();
            SimTime tx_time = fileHeader->getPayloadTimestamp();
            SimTime rx_delay = rx_time - tx_time;
            _time_delay_sum += rx_delay;

            SimTime time_since_last_packet = SIMTIME_ZERO;
            if (_time_packet_last > SIMTIME_ZERO)
                time_since_last_packet = rx_time - _time_packet_last;
            _time_packet_last = rx_time;

            double inst_tp = 0.0;
            _rx_byte_sum_window += rx_data_size;
            if (rx_time - _time_last_inst_tp_cal >= _time_window_size)
            {
                SimTime win = rx_time - _time_last_inst_tp_cal;
                inst_tp = (double)_rx_byte_sum_window / win.dbl();
                _rx_byte_sum_window = 0;
                _time_last_inst_tp_cal = rx_time;
            }

            double loss_rate = 0.0;
            if (_tx_seq_id > 0)
            {
                unsigned long expected_count = _tx_seq_id + 1;
                unsigned long received_count = _received_seqs.size();
                unsigned long lost_count = expected_count - received_count;
                loss_rate = (double)lost_count / (double)expected_count;
            }

            _temp_str << rx_time.dbl() << "," 
                      << _rx_count << "," 
                      << rx_delay << ","
                      << time_since_last_packet << "," 
                      << inst_tp << "," 
                      << loss_rate << "\n";
            _temp_str_counter++;

            if (_temp_str_counter >= 200)
            {
                if (_result_csv.is_open())
                {
                    _result_csv << _temp_str.str();
                    _result_csv.flush();
                }
                _temp_str.str("");
                _temp_str.clear();
                _temp_str_counter = 0;
            }
        }
    }
    catch (const std::exception& e) {
        EV_WARN << "Error processing packet: " << e.what() << "\n";
    }
    
    delete packet;
}

void simu5g::FileReceiverTcp::socketAvailable(TcpSocket *socket, TcpAvailableInfo *availableInfo)
{
    socket->accept(availableInfo->getNewSocketId());
}

void simu5g::FileReceiverTcp::socketEstablished(TcpSocket *socket) {}

void simu5g::FileReceiverTcp::socketPeerClosed(TcpSocket *socket) 
{ 
    socket->close(); 
}

void simu5g::FileReceiverTcp::socketClosed(TcpSocket *socket) {}

void simu5g::FileReceiverTcp::socketFailure(TcpSocket *socket, int code) {}

void simu5g::FileReceiverTcp::socketStatusArrived(TcpSocket *socket, TcpStatusInfo *status) 
{ 
    delete status; 
}

void simu5g::FileReceiverTcp::socketDeleted(TcpSocket *socket) {}

void simu5g::FileReceiverTcp::finish()
{
    double avg_delay = 0.0;
    SimTime cum_set_time = simTime() - getSimulation()->getWarmupPeriod();
    
    if (cum_set_time > 0 && _rx_count > 0)
        avg_delay = _time_delay_sum.dbl() / (double)_rx_count;

    double final_loss_rate = 0.0;
    if (_tx_seq_id > 0)
    {
        unsigned long expected_count = _tx_seq_id + 1;
        unsigned long received_count = _received_seqs.size();
        unsigned long lost_count = expected_count - received_count;
        final_loss_rate = (double)lost_count / (double)expected_count;
    }

    if (_result_csv.is_open())
    {
        if (_temp_str_counter > 0)
            _result_csv << _temp_str.str();

        _result_csv << endl << "Final Statistics" << endl
                   << "Frames Received: " << _received_seqs.size() << "/" << (_tx_seq_id + 1) << "\n"
                   << "Average Delay: " << avg_delay << " seconds\n"
                   << "Frame Loss Rate: " << (final_loss_rate * 100) << "%\n";
        _result_csv.close();
    }
}
