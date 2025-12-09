//
// TCP File Transfer modules
//

package simu5g.apps.filetransfer_multicell;

import inet.applications.contract.IApp;

simple FileSenderTcp like IApp
{
    parameters:
        @class(FileSenderTcp);
        int localPort = default(-1);
        int destPort;
        string destAddress;
        int payloadSize @unit(B);
        int nFrames;
        double samplingTime @unit(s);
        double startTime @unit(s) = default(0s);
        
        @display("i=block/app");

    gates:
        input socketIn @labels(TcpCommand/up);
        output socketOut @labels(TcpCommand/down);
}

simple FileReceiverTcp like IApp
{
    parameters:
        @class(FileReceiverTcp);
        int localPort = default(-1);
        
        @display("i=block/app");

    gates:
        input socketIn @labels(TcpCommand/up);
        output socketOut @labels(TcpCommand/down);
}