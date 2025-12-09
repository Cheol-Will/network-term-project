package simu5g.apps.filetransfer_multicell;

import inet.applications.contract.IApp;

simple FileSenderQuic like IApp
{
    parameters:
        @class(FileSenderQuic);
        int localPort = default(-1);
        int destPort;
        string destAddress;
        int payloadSize @unit(B);
        int nFrames;
        double samplingTime @unit(s);
        double startTime @unit(s) = default(0s);
        
        @display("i=block/app");

    gates:
        input socketIn;
        output socketOut;
}

simple FileReceiverQuic like IApp
{
    parameters:
        @class(FileReceiverQuic);
        int localPort = default(-1);
        
        @display("i=block/app");

    gates:
        input socketIn;
        output socketOut;
}
