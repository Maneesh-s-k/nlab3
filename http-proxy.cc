#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include <map>
#include <string>
#include <fstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("HttpProxyServer");

struct CacheEntry {
    std::string content;
    Time timestamp;
    uint32_t size;
};

class HttpProxyServer : public Application {
public:
    HttpProxyServer() : m_proxySocket(0), m_cacheHits(0), m_cacheMisses(0), 
                        m_totalRequests(0) {}
    
    void Setup(uint16_t port, std::string filename) {
        m_port = port;
        m_logFile.open(filename.c_str());
        m_logFile << "Time,RequestNum,CacheHit,CacheHits,CacheMisses,HitRatio,ResponseTime\n";
    }
    
    uint32_t GetCacheHits() const { return m_cacheHits; }
    uint32_t GetCacheMisses() const { return m_cacheMisses; }
    uint32_t GetTotalRequests() const { return m_totalRequests; }

protected:
    void StartApplication() override {
        if (!m_proxySocket) {
            m_proxySocket = Socket::CreateSocket(GetNode(), TcpSocketFactory::GetTypeId());
            InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), m_port);
            m_proxySocket->Bind(local);
            m_proxySocket->Listen();
        }
        
        m_proxySocket->SetAcceptCallback(
            MakeNullCallback<bool, Ptr<Socket>, const Address &>(),
            MakeCallback(&HttpProxyServer::HandleAccept, this));
    }
    
    void StopApplication() override {
        if (m_proxySocket) {
            m_proxySocket->Close();
        }
        
        for (auto &entry : m_clientSockets) {
            entry.second->Close();
        }
        m_clientSockets.clear();
        m_logFile.close();
    }

private:
    void HandleAccept(Ptr<Socket> socket, const Address &from) {
        socket->SetRecvCallback(MakeCallback(&HttpProxyServer::HandleRead, this));
        socket->SetCloseCallbacks(
            MakeCallback(&HttpProxyServer::HandlePeerClose, this),
            MakeCallback(&HttpProxyServer::HandlePeerError, this));
        
        m_clientSockets[socket] = socket;
        m_requestTimes[socket] = Simulator::Now();
        
        NS_LOG_INFO("Proxy: Accepted connection from " << InetSocketAddress::ConvertFrom(from).GetIpv4());
    }
    
    void HandleRead(Ptr<Socket> socket) {
        Ptr<Packet> packet;
        Address from;
        
        while ((packet = socket->RecvFrom(from))) {
            uint8_t buffer[2048];
            uint32_t size = packet->CopyData(buffer, 2048);
            std::string request(reinterpret_cast<char*>(buffer), size);
            
            m_totalRequests++;
            Time requestTime = m_requestTimes[socket];
            
            NS_LOG_INFO("Proxy: Received request #" << m_totalRequests << " of size " << size);
            
            std::string url = ExtractUrl(request);
            bool cacheHit = false;
            Time responseTime;
            
            if (m_cache.find(url) != m_cache.end()) {
                NS_LOG_INFO("Proxy: Cache HIT for " << url);
                m_cacheHits++;
                cacheHit = true;
                
                std::string response = m_cache[url].content;
                responseTime = Simulator::Now() - requestTime;
                
                Ptr<Packet> responsePacket = Create<Packet>(
                    reinterpret_cast<const uint8_t*>(response.c_str()), response.length());
                socket->Send(responsePacket);
                
            } else {
                NS_LOG_INFO("Proxy: Cache MISS for " << url);
                m_cacheMisses++;
                cacheHit = false;
                
                Simulator::Schedule(MilliSeconds(50), &HttpProxyServer::FetchFromServer, 
                                  this, socket, url, requestTime);
                return;
            }
            
            double hitRatio = (m_totalRequests > 0) ? 
                (100.0 * m_cacheHits / m_totalRequests) : 0;
            
            m_logFile << Simulator::Now().GetSeconds() << "," 
                      << m_totalRequests << "," 
                      << (cacheHit ? 1 : 0) << ","
                      << m_cacheHits << "," 
                      << m_cacheMisses << ","
                      << hitRatio << ","
                      << responseTime.GetSeconds() << "\n";
        }
    }
    
    std::string ExtractUrl(const std::string &request) {
        size_t start = request.find("GET ");
        if (start == std::string::npos) return "unknown";
        
        start += 4;
        size_t end = request.find(" HTTP", start);
        if (end == std::string::npos) return "unknown";
        
        return request.substr(start, end - start);
    }
    
    void FetchFromServer(Ptr<Socket> clientSocket, std::string url, Time requestTime) {
        std::string response = "HTTP/1.1 200 OK\r\n";
        response += "Content-Type: text/html\r\n";
        
        std::string content = "<html><body><h1>Content for " + url + "</h1>";
        content += "<p>This is simulated content from the web server.</p>";
        content += "<p>Timestamp: " + std::to_string(Simulator::Now().GetSeconds()) + "</p>";
        content += "</body></html>";
        
        response += "Content-Length: " + std::to_string(content.length()) + "\r\n\r\n";
        response += content;
        
        CacheEntry entry;
        entry.content = response;
        entry.timestamp = Simulator::Now();
        entry.size = response.length();
        m_cache[url] = entry;
        
        Time responseTime = Simulator::Now() - requestTime;
        
        Ptr<Packet> responsePacket = Create<Packet>(
            reinterpret_cast<const uint8_t*>(response.c_str()), response.length());
        clientSocket->Send(responsePacket);
        
        double hitRatio = (m_totalRequests > 0) ? 
            (100.0 * m_cacheHits / m_totalRequests) : 0;
        
        m_logFile << Simulator::Now().GetSeconds() << "," 
                  << m_totalRequests << "," 
                  << 0 << ","
                  << m_cacheHits << "," 
                  << m_cacheMisses << ","
                  << hitRatio << ","
                  << responseTime.GetSeconds() << "\n";
    }
    
    void HandlePeerClose(Ptr<Socket> socket) {
        NS_LOG_INFO("Proxy: Client closed connection");
        m_clientSockets.erase(socket);
        m_requestTimes.erase(socket);
    }
    
    void HandlePeerError(Ptr<Socket> socket) {
        NS_LOG_INFO("Proxy: Client connection error");
        m_clientSockets.erase(socket);
        m_requestTimes.erase(socket);
    }

    Ptr<Socket> m_proxySocket;
    uint16_t m_port;
    std::map<Ptr<Socket>, Ptr<Socket>> m_clientSockets;
    std::map<std::string, CacheEntry> m_cache;
    std::map<Ptr<Socket>, Time> m_requestTimes;
    uint32_t m_cacheHits;
    uint32_t m_cacheMisses;
    uint32_t m_totalRequests;
    std::ofstream m_logFile;
};

class HttpClient : public Application {
public:
    HttpClient() : m_socket(0), m_totalRequests(0), m_completedRequests(0) {}
    
    void Setup(Address serverAddress, uint16_t port, std::vector<std::string> urls, double startDelay) {
        m_serverAddress = serverAddress;
        m_port = port;
        m_urls = urls;
        m_totalRequests = urls.size();
        m_startDelay = startDelay;
    }

protected:
    void StartApplication() override {
        Simulator::Schedule(Seconds(m_startDelay), &HttpClient::ConnectAndStart, this);
    }
    
    void ConnectAndStart() {
        m_socket = Socket::CreateSocket(GetNode(), TcpSocketFactory::GetTypeId());
        m_socket->Connect(InetSocketAddress(
            InetSocketAddress::ConvertFrom(m_serverAddress).GetIpv4(), m_port));
        
        m_socket->SetRecvCallback(MakeCallback(&HttpClient::HandleRead, this));
        m_socket->SetConnectCallback(
            MakeCallback(&HttpClient::ConnectionSucceeded, this),
            MakeCallback(&HttpClient::ConnectionFailed, this));
    }
    
    void StopApplication() override {
        if (m_socket) {
            m_socket->Close();
        }
    }

private:
    void ConnectionSucceeded(Ptr<Socket> socket) {
        NS_LOG_INFO("Client: Connected to proxy server");
        SendNextRequest();
    }
    
    void ConnectionFailed(Ptr<Socket> socket) {
        NS_LOG_ERROR("Client: Connection failed");
    }
    
    void SendNextRequest() {
        if (m_currentUrlIndex >= m_urls.size()) {
            return;
        }
        
        std::string url = m_urls[m_currentUrlIndex];
        std::string request = "GET " + url + " HTTP/1.1\r\n";
        request += "Host: proxy\r\n";
        request += "Connection: keep-alive\r\n\r\n";
        
        Ptr<Packet> packet = Create<Packet>(
            reinterpret_cast<const uint8_t*>(request.c_str()), request.length());
        
        m_socket->Send(packet);
        m_requestTimes[url] = Simulator::Now();
        
        NS_LOG_INFO("Client: Sent request for " << url);
        m_currentUrlIndex++;
    }
    
    void HandleRead(Ptr<Socket> socket) {
        Ptr<Packet> packet;
        
        while ((packet = socket->Recv())) {
            m_completedRequests++;
            
            NS_LOG_INFO("Client: Received response (completed " 
                        << m_completedRequests << "/" << m_totalRequests << ")");
            
            if (m_currentUrlIndex < m_urls.size()) {
                Simulator::Schedule(MilliSeconds(100), &HttpClient::SendNextRequest, this);
            } else if (m_completedRequests >= m_totalRequests) {
                Simulator::Schedule(Seconds(0.5), &HttpClient::StopApplication, this);
            }
        }
    }

    Ptr<Socket> m_socket;
    Address m_serverAddress;
    uint16_t m_port;
    std::vector<std::string> m_urls;
    uint32_t m_currentUrlIndex = 0;
    uint32_t m_totalRequests;
    uint32_t m_completedRequests;
    double m_startDelay;
    std::map<std::string, Time> m_requestTimes;
};

int main(int argc, char *argv[]) {
    uint32_t nClients = 5;
    std::string outputFile = "proxy_results.csv";
    
    CommandLine cmd;
    cmd.AddValue("nClients", "Number of clients", nClients);
    cmd.AddValue("outputFile", "Output CSV file", outputFile);
    cmd.Parse(argc, argv);
    
    LogComponentEnable("HttpProxyServer", LOG_LEVEL_INFO);
    
    NodeContainer nodes;
    nodes.Create(2 + nClients);
    
    Ptr<Node> proxyNode = nodes.Get(0);
    Ptr<Node> serverNode = nodes.Get(1);
    
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("5ms"));
    
    InternetStackHelper stack;
    stack.Install(nodes);
    
    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    
    NetDeviceContainer proxyServerLink = p2p.Install(proxyNode, serverNode);
    Ipv4InterfaceContainer proxyServerInterface = address.Assign(proxyServerLink);
    
    std::vector<std::string> testUrls = {
        "/page1.html", "/page2.html", "/page3.html", "/page4.html", "/page5.html"
    };
    
    uint16_t proxyPort = 8080;
    Ptr<HttpProxyServer> proxyApp = CreateObject<HttpProxyServer>();
    proxyApp->Setup(proxyPort, outputFile);
    proxyNode->AddApplication(proxyApp);
    proxyApp->SetStartTime(Seconds(0.0));
    proxyApp->SetStopTime(Seconds(30.0));
    
    for (uint32_t i = 0; i < nClients; i++) {
        Ptr<Node> clientNode = nodes.Get(2 + i);
        
        std::stringstream ss;
        ss << "10.1." << (i + 2) << ".0";
        address.SetBase(ss.str().c_str(), "255.255.255.0");
        
        NetDeviceContainer clientProxyLink = p2p.Install(clientNode, proxyNode);
        Ipv4InterfaceContainer clientProxyInterface = address.Assign(clientProxyLink);
        
        std::vector<std::string> clientUrls;
        for (size_t j = 0; j < testUrls.size(); j++) {
            clientUrls.push_back(testUrls[j]);
        }
        for (size_t j = 0; j < 2; j++) {
            clientUrls.push_back(testUrls[j]);
        }
        
        Ptr<HttpClient> clientApp = CreateObject<HttpClient>();
        clientApp->Setup(InetSocketAddress(proxyServerInterface.GetAddress(0), proxyPort), 
                        proxyPort, clientUrls, 1.0 + i * 0.5);
        clientNode->AddApplication(clientApp);
        clientApp->SetStartTime(Seconds(0.0));
        clientApp->SetStopTime(Seconds(30.0));
    }
    
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    
    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();
    
    Simulator::Stop(Seconds(30.0));
    Simulator::Run();
    
    std::cout << "\n=== HTTP Proxy Performance Statistics ===\n";
    std::cout << "Number of Clients: " << nClients << "\n";
    std::cout << "Total Requests: " << proxyApp->GetTotalRequests() << "\n";
    std::cout << "Cache Hits: " << proxyApp->GetCacheHits() << "\n";
    std::cout << "Cache Misses: " << proxyApp->GetCacheMisses() << "\n";
    
    if (proxyApp->GetTotalRequests() > 0) {
        std::cout << "Cache Hit Ratio: " 
                  << (double)proxyApp->GetCacheHits() / proxyApp->GetTotalRequests() * 100 
                  << "%\n\n";
    }
    
    monitor->CheckForLostPackets();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();
    
    double totalThroughput = 0;
    double totalDelay = 0;
    uint32_t flowCount = 0;
    
    for (auto const &entry : stats) {
        if (entry.second.rxPackets > 0) {
            double throughput = entry.second.rxBytes * 8.0 / 30.0 / 1000;
            double delay = entry.second.delaySum.GetSeconds() / entry.second.rxPackets;
            
            totalThroughput += throughput;
            totalDelay += delay;
            flowCount++;
        }
    }
    
    if (flowCount > 0) {
        std::cout << "Average Throughput: " << totalThroughput / flowCount << " Kbps\n";
        std::cout << "Average Delay: " << totalDelay / flowCount << " s\n";
    }
    
    Simulator::Destroy();
    return 0;
}