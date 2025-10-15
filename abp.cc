#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/error-model.h"
#include "ns3/flow-monitor-module.h"
#include <fstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("AlternatingBitProtocol");

// Custom ABP Header
class AbpHeader : public Header {
public:
    AbpHeader() : m_seqNum(0), m_ackNum(0), m_isAck(false), m_checksum(0) {}
    
    void SetSeqNum(uint32_t seq) { m_seqNum = seq; }
    uint32_t GetSeqNum() const { return m_seqNum; }
    
    void SetAckNum(uint32_t ack) { m_ackNum = ack; }
    uint32_t GetAckNum() const { return m_ackNum; }
    
    void SetIsAck(bool isAck) { m_isAck = isAck; }
    bool GetIsAck() const { return m_isAck; }
    
    void SetChecksum(uint32_t checksum) { m_checksum = checksum; }
    uint32_t GetChecksum() const { return m_checksum; }
    
    uint32_t ComputeChecksum(uint32_t data) const {
        return (m_seqNum ^ data) & 0xFFFF;
    }
    
    bool VerifyChecksum(uint32_t data) const {
        return m_checksum == ComputeChecksum(data);
    }
    
    static TypeId GetTypeId() {
        static TypeId tid = TypeId("ns3::AbpHeader")
            .SetParent<Header>()
            .AddConstructor<AbpHeader>();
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

// ABP Sender Application
class AbpSender : public Application {
public:
    AbpSender() : m_socket(0), m_seqNum(0), m_totalSent(0), m_retransmissions(0), 
                  m_waiting(false), m_packetSize(1024), m_packetsReceived(0) {}
    
    void Setup(Ptr<Socket> socket, Address address, uint32_t packetSize, uint32_t nPackets, std::string filename) {
        m_socket = socket;
        m_peer = address;
        m_packetSize = packetSize;
        m_nPackets = nPackets;
        m_logFile.open(filename.c_str());
        m_logFile << "Time,Event,SeqNum,Retransmissions,Throughput\n";
    }
    
    uint32_t GetRetransmissions() const { return m_retransmissions; }
    uint32_t GetTotalSent() const { return m_totalSent; }

protected:
    void StartApplication() override {
        m_socket->Bind();
        m_socket->Connect(m_peer);
        m_socket->SetRecvCallback(MakeCallback(&AbpSender::HandleRead, this));
        m_startTime = Simulator::Now();
        SendPacket();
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
    void SendPacket() {
        if (m_totalSent >= m_nPackets) {
            return;
        }
        
        Ptr<Packet> packet = Create<Packet>(m_packetSize);
        AbpHeader header;
        header.SetSeqNum(m_seqNum);
        header.SetIsAck(false);
        header.SetChecksum(header.ComputeChecksum(m_packetSize));
        
        packet->AddHeader(header);
        m_socket->Send(packet);
        m_waiting = true;
        
        double currentTime = Simulator::Now().GetSeconds();
        double throughput = (m_packetsReceived * m_packetSize * 8.0) / (currentTime - m_startTime.GetSeconds()) / 1000.0;
        
        m_logFile << currentTime << ",SEND," << m_seqNum << "," 
                  << m_retransmissions << "," << throughput << "\n";
        
        NS_LOG_INFO("Sender: Sent packet with SeqNum=" << m_seqNum 
                    << " at time " << currentTime);
        
        m_timeoutEvent = Simulator::Schedule(MilliSeconds(100), 
                                             &AbpSender::Timeout, this);
    }
    
    void Timeout() {
        NS_LOG_INFO("Sender: Timeout! Retransmitting SeqNum=" << m_seqNum);
        m_retransmissions++;
        
        double currentTime = Simulator::Now().GetSeconds();
        double throughput = (m_packetsReceived * m_packetSize * 8.0) / (currentTime - m_startTime.GetSeconds()) / 1000.0;
        
        m_logFile << currentTime << ",TIMEOUT," << m_seqNum << "," 
                  << m_retransmissions << "," << throughput << "\n";
        
        m_waiting = false;
        SendPacket();
    }
    
    void HandleRead(Ptr<Socket> socket) {
        Ptr<Packet> packet;
        Address from;
        
        while ((packet = socket->RecvFrom(from))) {
            AbpHeader header;
            packet->RemoveHeader(header);
            
            if (header.GetIsAck() && header.GetAckNum() == m_seqNum) {
                NS_LOG_INFO("Sender: Received ACK for SeqNum=" << m_seqNum);
                Simulator::Cancel(m_timeoutEvent);
                m_waiting = false;
                m_packetsReceived++;
                
                double currentTime = Simulator::Now().GetSeconds();
                double throughput = (m_packetsReceived * m_packetSize * 8.0) / (currentTime - m_startTime.GetSeconds()) / 1000.0;
                
                m_logFile << currentTime << ",ACK_RECV," << m_seqNum << "," 
                          << m_retransmissions << "," << throughput << "\n";
                
                m_seqNum = 1 - m_seqNum;
                m_totalSent++;
                
                if (m_totalSent < m_nPackets) {
                    Simulator::Schedule(MilliSeconds(10), &AbpSender::SendPacket, this);
                }
            }
        }
    }

    Ptr<Socket> m_socket;
    Address m_peer;
    uint32_t m_seqNum;
    uint32_t m_packetSize;
    uint32_t m_nPackets;
    uint32_t m_totalSent;
    uint32_t m_retransmissions;
    uint32_t m_packetsReceived;
    bool m_waiting;
    EventId m_timeoutEvent;
    std::ofstream m_logFile;
    Time m_startTime;
};

// ABP Receiver Application
class AbpReceiver : public Application {
public:
    AbpReceiver() : m_socket(0), m_expectedSeq(0), m_totalReceived(0) {}
    
    void Setup(Ptr<Socket> socket) {
        m_socket = socket;
    }
    
    uint32_t GetTotalReceived() const { return m_totalReceived; }

protected:
    void StartApplication() override {
        m_socket->Bind();
        m_socket->SetRecvCallback(MakeCallback(&AbpReceiver::HandleRead, this));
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
            AbpHeader header;
            packet->RemoveHeader(header);
            
            if (!header.GetIsAck()) {
                NS_LOG_INFO("Receiver: Received packet with SeqNum=" << header.GetSeqNum());
                
                if (header.GetSeqNum() == m_expectedSeq) {
                    m_totalReceived++;
                    m_expectedSeq = 1 - m_expectedSeq;
                    NS_LOG_INFO("Receiver: Accepting packet, new expectedSeq=" << m_expectedSeq);
                } else {
                    NS_LOG_INFO("Receiver: Duplicate packet, discarding");
                }
                
                SendAck(from, header.GetSeqNum());
            }
        }
    }
    
    void SendAck(Address to, uint32_t ackNum) {
        Ptr<Packet> ackPacket = Create<Packet>(0);
        AbpHeader ackHeader;
        ackHeader.SetIsAck(true);
        ackHeader.SetAckNum(ackNum);
        
        ackPacket->AddHeader(ackHeader);
        m_socket->SendTo(ackPacket, 0, to);
        
        NS_LOG_INFO("Receiver: Sent ACK for SeqNum=" << ackNum);
    }

    Ptr<Socket> m_socket;
    uint32_t m_expectedSeq;
    uint32_t m_totalReceived;
};

int main(int argc, char *argv[]) {
    double errorRate = 0.1;
    uint32_t packetSize = 1024;
    uint32_t nPackets = 100;
    std::string outputFile = "abp_results.csv";
    
    CommandLine cmd;
    cmd.AddValue("errorRate", "Packet error rate", errorRate);
    cmd.AddValue("packetSize", "Packet size in bytes", packetSize);
    cmd.AddValue("nPackets", "Number of packets to send", nPackets);
    cmd.AddValue("outputFile", "Output CSV file", outputFile);
    cmd.Parse(argc, argv);
    
    LogComponentEnable("AlternatingBitProtocol", LOG_LEVEL_INFO);
    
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
    
    Ptr<AbpReceiver> receiver = CreateObject<AbpReceiver>();
    receiver->Setup(recvSocket);
    nodes.Get(1)->AddApplication(receiver);
    receiver->SetStartTime(Seconds(0.0));
    receiver->SetStopTime(Seconds(20.0));
    
    Ptr<Socket> sendSocket = Socket::CreateSocket(nodes.Get(0), UdpSocketFactory::GetTypeId());
    InetSocketAddress remote = InetSocketAddress(interfaces.GetAddress(1), port);
    
    Ptr<AbpSender> sender = CreateObject<AbpSender>();
    sender->Setup(sendSocket, remote, packetSize, nPackets, outputFile);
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
    
    std::cout << "\n=== ABP Performance Statistics ===\n";
    std::cout << "Error Rate: " << errorRate << "\n";
    std::cout << "Packets Sent: " << sender->GetTotalSent() << "\n";
    std::cout << "Packets Received: " << receiver->GetTotalReceived() << "\n";
    std::cout << "Retransmissions: " << sender->GetRetransmissions() << "\n";
    
    for (auto const &entry : stats) {
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(entry.first);
        std::cout << "Flow " << entry.first << " (" << t.sourceAddress << " -> " 
                  << t.destinationAddress << ")\n";
        std::cout << "  Tx Packets: " << entry.second.txPackets << "\n";
        std::cout << "  Rx Packets: " << entry.second.rxPackets << "\n";
        std::cout << "  Throughput: " << entry.second.rxBytes * 8.0 / 20.0 / 1000 << " Kbps\n";
        std::cout << "  Mean Delay: " << entry.second.delaySum.GetSeconds() / entry.second.rxPackets << " s\n";
    }
    
    Simulator::Destroy();
    return 0;
}