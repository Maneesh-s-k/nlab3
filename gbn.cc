#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/error-model.h"
#include "ns3/flow-monitor-module.h"
#include <fstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("GoBackNProtocol");

class GbnHeader : public Header {
public:
    GbnHeader() : m_seqNum(0), m_ackNum(0), m_isAck(false), m_checksum(0) {}
    
    void SetSeqNum(uint32_t seq) { m_seqNum = seq; }
    uint32_t GetSeqNum() const { return m_seqNum; }
    
    void SetAckNum(uint32_t ack) { m_ackNum = ack; }
    uint32_t GetAckNum() const { return m_ackNum; }
    
    void SetIsAck(bool isAck) { m_isAck = isAck; }
    bool GetIsAck() const { return m_isAck; }
    
    void SetChecksum(uint32_t checksum) { m_checksum = checksum; }
    uint32_t GetChecksum() const { return m_checksum; }
    
    static TypeId GetTypeId() {
        static TypeId tid = TypeId("ns3::GbnHeader")
            .SetParent<Header>()
            .AddConstructor<GbnHeader>();
        return tid;
    }
    
    TypeId GetInstanceTypeId() const override { return GetTypeId(); }
    
    uint32_t GetSerializedSize() const override { return 13; }
    
    void Serialize(Buffer::Iterator start) const override {
        start.WriteHtonU32(m_seqNum);
        start.WriteHtonU32(m_ackNum);
        start.WriteU8(m_isAck ? 1 : 0);
        start.WriteHtonU32(m_checksum);
    }
    
    uint32_t Deserialize(Buffer::Iterator start) override {
        m_seqNum = start.ReadNtohU32();
        m_ackNum = start.ReadNtohU32();
        m_isAck = (start.ReadU8() == 1);
        m_checksum = start.ReadNtohU32();
        return GetSerializedSize();
    }
    
    void Print(std::ostream &os) const override {
        os << "SeqNum=" << m_seqNum << " AckNum=" << m_ackNum 
           << " IsAck=" << m_isAck << " Checksum=" << m_checksum;
    }

private:
    uint32_t m_seqNum;
    uint32_t m_ackNum;
    bool m_isAck;
    uint32_t m_checksum;
};

class GbnSender : public Application {
public:
    GbnSender() : m_socket(0), m_base(0), m_nextSeqNum(0), m_windowSize(4),
                  m_totalSent(0), m_retransmissions(0), m_packetSize(1024),
                  m_totalGoodput(0), m_packetsAcked(0) {}
    
    void Setup(Ptr<Socket> socket, Address address, uint32_t packetSize, 
               uint32_t nPackets, uint32_t windowSize, std::string filename) {
        m_socket = socket;
        m_peer = address;
        m_packetSize = packetSize;
        m_nPackets = nPackets;
        m_windowSize = windowSize;
        m_logFile.open(filename.c_str());
        m_logFile << "Time,Event,SeqNum,Base,WindowUtil,Goodput,PacketLoss\n";
    }
    
    uint32_t GetRetransmissions() const { return m_retransmissions; }
    uint32_t GetTotalGoodput() const { return m_totalGoodput; }

protected:
    void StartApplication() override {
        m_socket->Bind();
        m_socket->Connect(m_peer);
        m_socket->SetRecvCallback(MakeCallback(&GbnSender::HandleRead, this));
        m_startTime = Simulator::Now();
        SendPackets();
    }
    
    void StopApplication() override {
        if (m_socket) {
            m_socket->Close();
        }
        if (m_timeoutEvent.IsRunning()) {
            Simulator::Cancel(m_timeoutEvent);
        }
        m_logFile.close();
    }

private:
    void SendPackets() {
        while (m_nextSeqNum < m_base + m_windowSize && m_nextSeqNum < m_nPackets) {
            SendPacket(m_nextSeqNum);
            m_nextSeqNum++;
        }
        
        if (m_base < m_nextSeqNum && !m_timeoutEvent.IsRunning()) {
            m_timeoutEvent = Simulator::Schedule(MilliSeconds(200), 
                                                 &GbnSender::Timeout, this);
        }
    }
    
    void SendPacket(uint32_t seqNum) {
        Ptr<Packet> packet = Create<Packet>(m_packetSize);
        GbnHeader header;
        header.SetSeqNum(seqNum);
        header.SetIsAck(false);
        header.SetChecksum(seqNum ^ m_packetSize);
        
        packet->AddHeader(header);
        m_socket->Send(packet);
        
        if (m_sentPackets.find(seqNum) == m_sentPackets.end()) {
            m_sentPackets[seqNum] = packet->Copy();
            m_totalSent++;
        }
        
        double currentTime = Simulator::Now().GetSeconds();
        double windowUtil = (double)(m_nextSeqNum - m_base) / m_windowSize;
        double goodput = (m_totalGoodput * 8.0) / ((currentTime - m_startTime.GetSeconds()) * 1000.0);
        double packetLoss = m_retransmissions;
        
        m_logFile << currentTime << ",SEND," << seqNum << "," << m_base << "," 
                  << windowUtil << "," << goodput << "," << packetLoss << "\n";
        
        NS_LOG_INFO("Sender: Sent packet SeqNum=" << seqNum 
                    << " (Base=" << m_base << ", Next=" << m_nextSeqNum 
                    << ", Window=" << m_windowSize << ") at time " << currentTime);
    }
    
    void Timeout() {
        NS_LOG_INFO("Sender: TIMEOUT! Retransmitting from Base=" << m_base 
                    << " to " << (m_nextSeqNum - 1));
        
        for (uint32_t i = m_base; i < m_nextSeqNum; i++) {
            if (m_sentPackets.find(i) != m_sentPackets.end()) {
                Ptr<Packet> packet = m_sentPackets[i]->Copy();
                m_socket->Send(packet);
                m_retransmissions++;
                
                double currentTime = Simulator::Now().GetSeconds();
                double windowUtil = (double)(m_nextSeqNum - m_base) / m_windowSize;
                double goodput = (m_totalGoodput * 8.0) / ((currentTime - m_startTime.GetSeconds()) * 1000.0);
                
                m_logFile << currentTime << ",RETX," << i << "," << m_base << "," 
                          << windowUtil << "," << goodput << "," << m_retransmissions << "\n";
                
                NS_LOG_INFO("Sender: Retransmitting SeqNum=" << i);
            }
        }
        
        m_timeoutEvent = Simulator::Schedule(MilliSeconds(200), 
                                             &GbnSender::Timeout, this);
    }
    
    void HandleRead(Ptr<Socket> socket) {
        Ptr<Packet> packet;
        Address from;
        
        while ((packet = socket->RecvFrom(from))) {
            GbnHeader header;
            packet->RemoveHeader(header);
            
            if (header.GetIsAck()) {
                uint32_t ackNum = header.GetAckNum();
                
                NS_LOG_INFO("Sender: Received cumulative ACK=" << ackNum 
                            << " at time " << Simulator::Now().GetSeconds());
                
                if (ackNum >= m_base) {
                    for (uint32_t i = m_base; i <= ackNum && i < m_nPackets; i++) {
                        m_totalGoodput += m_packetSize;
                        m_packetsAcked++;
                    }
                    
                    m_base = ackNum + 1;
                    
                    double currentTime = Simulator::Now().GetSeconds();
                    double windowUtil = (double)(m_nextSeqNum - m_base) / m_windowSize;
                    double goodput = (m_totalGoodput * 8.0) / ((currentTime - m_startTime.GetSeconds()) * 1000.0);
                    
                    m_logFile << currentTime << ",ACK," << ackNum << "," << m_base << "," 
                              << windowUtil << "," << goodput << "," << m_retransmissions << "\n";
                    
                    if (m_base == m_nextSeqNum) {
                        Simulator::Cancel(m_timeoutEvent);
                    } else {
                        Simulator::Cancel(m_timeoutEvent);
                        m_timeoutEvent = Simulator::Schedule(MilliSeconds(200), 
                                                             &GbnSender::Timeout, this);
                    }
                    
                    if (m_nextSeqNum < m_nPackets) {
                        Simulator::Schedule(MilliSeconds(10), 
                                          &GbnSender::SendPackets, this);
                    }
                }
            }
        }
    }

    Ptr<Socket> m_socket;
    Address m_peer;
    uint32_t m_base;
    uint32_t m_nextSeqNum;
    uint32_t m_windowSize;
    uint32_t m_packetSize;
    uint32_t m_nPackets;
    uint32_t m_totalSent;
    uint32_t m_retransmissions;
    uint32_t m_totalGoodput;
    uint32_t m_packetsAcked;
    EventId m_timeoutEvent;
    std::map<uint32_t, Ptr<Packet>> m_sentPackets;
    std::ofstream m_logFile;
    Time m_startTime;
};

class GbnReceiver : public Application {
public:
    GbnReceiver() : m_socket(0), m_expectedSeq(0), m_totalReceived(0) {}
    
    void Setup(Ptr<Socket> socket) {
        m_socket = socket;
    }
    
    uint32_t GetTotalReceived() const { return m_totalReceived; }

protected:
    void StartApplication() override {
        m_socket->Bind();
        m_socket->SetRecvCallback(MakeCallback(&GbnReceiver::HandleRead, this));
    }
    
    void StopApplication() override {
        if (m_socket) {
            m_socket->Close();
        }
    }

private:
    void HandleRead(Ptr<Socket> socket) {
        Ptr<Packet> packet;
        Address from;
        
        while ((packet = socket->RecvFrom(from))) {
            GbnHeader header;
            packet->RemoveHeader(header);
            
            if (!header.GetIsAck()) {
                uint32_t seqNum = header.GetSeqNum();
                
                NS_LOG_INFO("Receiver: Received packet SeqNum=" << seqNum 
                            << " (Expected=" << m_expectedSeq << ")");
                
                if (seqNum == m_expectedSeq) {
                    m_totalReceived++;
                    m_expectedSeq++;
                    SendAck(from, m_expectedSeq - 1);
                } else if (seqNum < m_expectedSeq) {
                    NS_LOG_INFO("Receiver: Duplicate packet SeqNum=" << seqNum);
                    SendAck(from, m_expectedSeq - 1);
                } else {
                    NS_LOG_INFO("Receiver: Out-of-order packet SeqNum=" << seqNum 
                                << ", discarding");
                    SendAck(from, m_expectedSeq - 1);
                }
            }
        }
    }
    
    void SendAck(Address to, uint32_t ackNum) {
        Ptr<Packet> ackPacket = Create<Packet>(0);
        GbnHeader ackHeader;
        ackHeader.SetIsAck(true);
        ackHeader.SetAckNum(ackNum);
        
        ackPacket->AddHeader(ackHeader);
        m_socket->SendTo(ackPacket, 0, to);
        
        NS_LOG_INFO("Receiver: Sent cumulative ACK=" << ackNum);
    }

    Ptr<Socket> m_socket;
    uint32_t m_expectedSeq;
    uint32_t m_totalReceived;
};

int main(int argc, char *argv[]) {
    double errorRate = 0.1;
    uint32_t packetSize = 1024;
    uint32_t nPackets = 100;
    uint32_t windowSize = 4;
    std::string outputFile = "gbn_results.csv";
    
    CommandLine cmd;
    cmd.AddValue("errorRate", "Packet error rate", errorRate);
    cmd.AddValue("packetSize", "Packet size in bytes", packetSize);
    cmd.AddValue("nPackets", "Number of packets to send", nPackets);
    cmd.AddValue("windowSize", "Sender window size", windowSize);
    cmd.AddValue("outputFile", "Output CSV file", outputFile);
    cmd.Parse(argc, argv);
    
    LogComponentEnable("GoBackNProtocol", LOG_LEVEL_INFO);
    
    NodeContainer nodes;
    nodes.Create(2);
    
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("1Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("10ms"));
    
    NetDeviceContainer devices = pointToPoint.Install(nodes);
    
    Ptr<RateErrorModel> em = CreateObject<RateErrorModel>();
    em->SetAttribute("ErrorRate", DoubleValue(errorRate));
    devices.Get(1)->SetAttribute("ReceiveErrorModel", PointerValue(em));
    
    InternetStackHelper stack;
    stack.Install(nodes);
    
    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = address.Assign(devices);
    
    uint16_t port = 9;
    
    Ptr<Socket> recvSocket = Socket::CreateSocket(nodes.Get(1), UdpSocketFactory::GetTypeId());
    InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), port);
    recvSocket->Bind(local);
    
    Ptr<GbnReceiver> receiver = CreateObject<GbnReceiver>();
    receiver->Setup(recvSocket);
    nodes.Get(1)->AddApplication(receiver);
    receiver->SetStartTime(Seconds(0.0));
    receiver->SetStopTime(Seconds(20.0));
    
    Ptr<Socket> sendSocket = Socket::CreateSocket(nodes.Get(0), UdpSocketFactory::GetTypeId());
    InetSocketAddress remote = InetSocketAddress(interfaces.GetAddress(1), port);
    
    Ptr<GbnSender> sender = CreateObject<GbnSender>();
    sender->Setup(sendSocket, remote, packetSize, nPackets, windowSize, outputFile);
    nodes.Get(0)->AddApplication(sender);
    sender->SetStartTime(Seconds(1.0));
    sender->SetStopTime(Seconds(20.0));
    
    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();
    
    Simulator::Stop(Seconds(20.0));
    Simulator::Run();
    
    monitor->CheckForLostPackets();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();
    
    std::cout << "\n=== GBN Performance Statistics ===\n";
    std::cout << "Window Size: " << windowSize << "\n";
    std::cout << "Error Rate: " << errorRate << "\n";
    std::cout << "Packets Received: " << receiver->GetTotalReceived() << "\n";
    std::cout << "Retransmissions: " << sender->GetRetransmissions() << "\n";
    std::cout << "Total Goodput: " << sender->GetTotalGoodput() << " bytes\n";
    std::cout << "Goodput Rate: " << sender->GetTotalGoodput() * 8.0 / 20.0 / 1000 << " Kbps\n";
    
    for (auto const &entry : stats) {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(entry.first);
        std::cout << "Flow " << entry.first << " (" << t.sourceAddress << " -> " 
                  << t.destinationAddress << ")\n";
        std::cout << "  Tx Packets: " << entry.second.txPackets << "\n";
        std::cout << "  Rx Packets: " << entry.second.rxPackets << "\n";
        std::cout << "  Throughput: " << entry.second.rxBytes * 8.0 / 20.0 / 1000 << " Kbps\n";
    }
    
    Simulator::Destroy();
    return 0;