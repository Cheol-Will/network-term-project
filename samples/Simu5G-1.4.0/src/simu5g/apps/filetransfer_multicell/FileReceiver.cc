#include "FileReceiver.h"
#include <limits>
#include <iomanip>  


Define_Module(FileReceiver);
using namespace inet;
using namespace omnetpp;
using namespace std;

void FileReceiver::initialize(int stage)
{
    cSimpleModule::initialize(stage);

    if (stage == INITSTAGE_LOCAL) // Initialzie
    {
        // variables initialize
        _rx_count = 0;                  // Number of successfully received packets
        _rx_byte_sum_window = 0;        // Received bytes in the current window

        _tx_seq_id = 0;
        _rx_seq_id = 0;
        _loss_seq_id_cnt = 0;

        _time_delay_sum = SIMTIME_ZERO;             // Total delay time (for averaging)
        _time_packet_last = SIMTIME_ZERO;           // Timestamp of the last received packet
        _time_last_inst_tp_cal = SIMTIME_ZERO;      // Last throughput calculation time
        _time_window_size = WINDOW_SIZE;            // Throughput calculation window size (100ms)

        _temp_str.str("");
        _temp_str.clear();
        _temp_str_counter = 0;


        // Creat CSV file
        stringstream fileName;

        int ueIndex = getParentModule()->getIndex();
        std::ostringstream ueStr;
        ueStr << std::setw(2) << std::setfill('0') << ueIndex;
        int runNumber = getEnvir()->getConfigEx()->getActiveRunNumber();
        std::ostringstream runStr;
        runStr << std::setw(2) << std::setfill('0') << runNumber;

        fileName << "results/run" << runStr.str() << "_ue" << ueStr.str() << "_stats.csv";
        
        _result_csv.open(fileName.str());
        if (_result_csv.is_open())
        {
            _result_csv << "Time" << "," << "Rx_ID" << "," << "Rx_Delay" << "," << "Rx_Gap" << "," << "Inst_Tp" << "," << "LossRate" << "\n";
        }
    }
    else if (stage == INITSTAGE_APPLICATION_LAYER) // Socket Initialize
    {
        int port = par("localPort");

        if (port != -1)
        {
            socket.setOutputGate(gate("socketOut"));
            socket.bind(port);
        }
    }
}

// Term Project: Task 2
void FileReceiver::handleMessage(cMessage *msg)
{
    // Ignore self-messages
    // Handle only incoming external messages - Sender Send msg
    if (msg->isSelfMessage())
    {
        return;
    }

    Packet* pPacket = check_and_cast<Packet*>(msg);
    auto fileHeader = pPacket->popAtFront<FilePacket>();

    // tx sequence id get
    _tx_seq_id = fileHeader->getIDframe();


    // [to be modify]
    // Loss Packet Check
    if (_rx_seq_id > 0) {
        int missing = _tx_seq_id - (_rx_seq_id + 1);
        if (missing > 0)
            _loss_seq_id_cnt += missing;
    }
    _rx_seq_id = _tx_seq_id;


    // increas rx frame count
    _rx_count++;

    // Warmup: Initializing Time
    if (simTime() > getSimulation()->getWarmupPeriod())
    {
        // packet receive time
        SimTime rx_time = simTime();

        // rx payload size set
        int rx_data_size = fileHeader->getPayloadSize();


        // [to be modify]
        // Calculate packet delay - Rx Delay
        SimTime rx_delay = SIMTIME_ZERO;
        SimTime tx_time = fileHeader->getPayloadTimestamp();
        rx_delay = rx_time - tx_time;

        _time_delay_sum += rx_delay;


        // [to be modify]
        // Calculate time since last packet - Rx Gap
        SimTime time_since_last_packet = SIMTIME_ZERO;
        if (_time_packet_last > SIMTIME_ZERO)
            time_since_last_packet = rx_time - _time_packet_last;
        _time_packet_last = rx_time;


        // [to be modify]
        // Instant Throughput
        double inst_tp = 0.0;
        _rx_byte_sum_window += rx_data_size;
        if (rx_time - _time_last_inst_tp_cal >= _time_window_size)
        {
            SimTime win = rx_time - _time_last_inst_tp_cal;
            inst_tp = (double)_rx_byte_sum_window / win.dbl();
            _rx_byte_sum_window = 0;
            _time_last_inst_tp_cal = rx_time;
        }


        // [to be modify]
        // Loss Rate
        double loss_rate = 0.0;

        if (_tx_seq_id > 0)
            loss_rate = (double)_loss_seq_id_cnt / (double)(_tx_seq_id + 1);


        // temp str wirte
        _temp_str << rx_time.dbl() << ","
                << _rx_count << ","
                << rx_delay << ","
                << time_since_last_packet << ","
                << inst_tp << ","
                << loss_rate << "\n";
        _temp_str_counter++;

        // csv flush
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

    delete msg;
}




void FileReceiver::finish()
{
    double avg_tp = 0.0;
    double avg_delay = 0.0;

    SimTime cum_set_time = simTime() - getSimulation()->getWarmupPeriod();

    if (cum_set_time > 0)
    {
        avg_delay = (double)(_time_delay_sum.dbl() / (double)_rx_count);
    }

    double last_loss_rate = 0;
    if (_tx_seq_id > 0)
    {
        last_loss_rate = (double)((double)(_loss_seq_id_cnt) / (double)(_tx_seq_id + 1));
    }


    if (_result_csv.is_open())
    {
        // csv file write
        if (_temp_str_counter > 0)
        {
            if (_result_csv.is_open())
            {
                _result_csv << _temp_str.str();
            }
            _temp_str.str("");
            _temp_str.clear();
            _temp_str_counter = 0;
        }

        _result_csv << endl << "Final Statistics" << endl
                   << "Frames Received(Current/Total): " << _rx_count << "/" << (_tx_seq_id + 1) <<"\n"
                   << "Average Delay: " << avg_delay << " seconds\n"
                   << "Frame Loss Rate: " << (last_loss_rate * 100) << "%\n";
        _result_csv.close();
    }
}
