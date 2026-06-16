// Copyright (c) 2019 Centre Tecnologic de Telecomunicacions de Catalunya (CTTC)
//
// SPDX-License-Identifier: GPL-2.0-only

/**
 * @file cttc-nr-demo.cc
 * @brief 5G NR evaluation framework tracking QoS performance limits.
 * Outputs PCAP captures, raw ASCII traces, and clean dataset matrices.
 */

// Includes all NS3 antenna models (beam patterns, isotropic, 3GPP models)
#include "ns3/antenna-module.h"
// Includes all NS3 application helpers (UdpClient, UdpServer, etc.)
#include "ns3/applications-module.h"
// Includes the building/obstacle propagation environment module
#include "ns3/buildings-module.h"
// Includes the configuration store for saving and loading simulation attributes
#include "ns3/config-store-module.h"
// Includes the core NS3 engine (Time, Simulator, RandomVariables, CommandLine)
#include "ns3/core-module.h"
// Includes the FlowMonitor tool for per-flow throughput, delay, and jitter stats
#include "ns3/flow-monitor-module.h"
// Includes internet application helpers (ping, etc.)
#include "ns3/internet-apps-module.h"
// Includes the full TCP/IP protocol stack (IPv4, ARP, UDP, TCP, routing)
#include "ns3/internet-module.h"
// Includes all mobility models (ConstantPosition, RandomWalk, Waypoint, etc.)
#include "ns3/mobility-module.h"
// Includes the full 5G NR module (NrHelper, NrEpcHelper, Beamforming, Bearers)
#include "ns3/nr-module.h"
// Includes the Point-to-Point link helper for creating wired backhaul links
#include "ns3/point-to-point-module.h"
// Standard C++ file stream library for writing output data files
#include <fstream>
// Standard C++ input/output library for terminal printing
#include <iostream>

// Allows writing NS3 class names directly without the ns3:: prefix
using namespace ns3;

// Registers a named logging channel "CttcNrDemo" so NS_LOG can filter this file's messages
NS_LOG_COMPONENT_DEFINE("CttcNrDemo");

int
main(int argc, char* argv[])
{
    // ---------------------------------------------------------------
    // Scenario Parameters
    // ---------------------------------------------------------------

    // Number of gNB base stations to deploy in the simulation grid
    uint16_t gNbNum = 1;
    // Number of User Equipment (UE) devices attached per gNB
    uint16_t ueNumPergNb = 2;
    // Flag to enable verbose NS3 component logging to the terminal
    bool logging = false;
    // Flag to activate a second 28.2 GHz band alongside the primary 28 GHz band
    bool doubleOperationalBand = true;

    // ---------------------------------------------------------------
    // Traffic Parameters
    // ---------------------------------------------------------------

    // Payload size in bytes for URLLC (Ultra-Reliable Low Latency) packets
    uint32_t udpPacketSizeULL = 100;
    // Payload size in bytes for Best Effort / Voice traffic packets
    uint32_t udpPacketSizeBe = 1252;
    // Packet generation rate (packets/second) for the URLLC UDP client
    // This is the primary variable swept across runs to generate the GNU plot curves
    uint32_t lambdaULL = 10000;
    // Packet generation rate (packets/second) for the Voice UDP client
    uint32_t lambdaBe = 10000;

    // Total wall-clock simulation time (start to stop)
    Time simTime = MilliSeconds(1000);
    // Time at which UDP client applications begin transmitting packets
    Time udpAppStartTime = MilliSeconds(400);

    // 5G NR numerology index for Bandwidth Part 1 (higher = shorter slot duration)
    uint16_t numerologyBwp1 = 4;
    // Center frequency in Hz for the first operational band (28 GHz mmWave)
    double centralFrequencyBand1 = 28e9;
    // Channel bandwidth in Hz for the first operational band (50 MHz)
    double bandwidthBand1 = 50e6;
    // 5G NR numerology index for Bandwidth Part 2
    uint16_t numerologyBwp2 = 2;
    // Center frequency in Hz for the second operational band (28.2 GHz mmWave)
    double centralFrequencyBand2 = 28.2e9;
    // Channel bandwidth in Hz for the second operational band (50 MHz)
    double bandwidthBand2 = 50e6;
    // Total transmit power in dBm shared across all bandwidth parts
    double totalTxPower = 35;

    // ---------------------------------------------------------------
    // Command Line Parsing
    // Allows overriding any parameter at runtime without recompiling.
    // Example: ./ns3 run "cttc-nr-demo --lambdaUll=50000 --lambdaBe=50000"
    // ---------------------------------------------------------------
    CommandLine cmd(__FILE__);
    cmd.AddValue("gNbNum",               "The number of gNbs",                          gNbNum);
    cmd.AddValue("ueNumPergNb",          "The number of UE per gNb",                    ueNumPergNb);
    cmd.AddValue("logging",              "Enable logging",                               logging);
    cmd.AddValue("doubleOperationalBand","Simulate two operational bands",               doubleOperationalBand);
    cmd.AddValue("packetSizeUll",        "packet size for ultra low latency traffic",    udpPacketSizeULL);
    cmd.AddValue("packetSizeBe",         "packet size for best effort traffic",          udpPacketSizeBe);
    cmd.AddValue("lambdaUll",            "Packets per second for ULL traffic",           lambdaULL);
    cmd.AddValue("lambdaBe",             "Packets per second for BE traffic",            lambdaBe);
    cmd.AddValue("simTime",              "Simulation time",                              simTime);
    cmd.AddValue("numerologyBwp1",       "Numerology for BWP 1",                        numerologyBwp1);
    cmd.AddValue("centralFrequencyBand1","Frequency for band 1",                        centralFrequencyBand1);
    cmd.AddValue("bandwidthBand1",       "Bandwidth for band 1",                        bandwidthBand1);
    cmd.AddValue("numerologyBwp2",       "Numerology for BWP 2",                        numerologyBwp2);
    cmd.AddValue("centralFrequencyBand2","Frequency for band 2",                        centralFrequencyBand2);
    cmd.AddValue("bandwidthBand2",       "Bandwidth for band 2",                        bandwidthBand2);
    cmd.AddValue("totalTxPower",         "Total transmit power",                        totalTxPower);
    // Processes all terminal arguments and maps them to the variables above
    cmd.Parse(argc, argv);

    // Enable verbose per-packet logging on UdpClient, UdpServer, and NrPdcp if requested
    if (logging)
    {
        LogComponentEnable("UdpClient", LOG_LEVEL_INFO);
        LogComponentEnable("UdpServer", LOG_LEVEL_INFO);
        LogComponentEnable("NrPdcp",    LOG_LEVEL_INFO);
    }

    // Set RLC Unacknowledged Mode buffer to a very large value to prevent artificial drops
    // This isolates wireless channel performance from buffer overflow artifacts
    Config::SetDefault("ns3::NrRlcUm::MaxTxBufferSize", UintegerValue(999999999));

    // ---------------------------------------------------------------
    // Scenario Generation: Build the physical grid of gNBs and UEs
    // ---------------------------------------------------------------

    // Seed for the random number streams used in scenario placement
    int64_t randomStream = 1;

    // GridScenarioHelper automates placement of base stations and UEs in a regular grid
    GridScenarioHelper gridScenario;
    gridScenario.SetRows(1);                                    // Single row of base stations
    gridScenario.SetColumns(gNbNum);                            // One column per gNB
    gridScenario.SetHorizontalBsDistance(10.0);                 // 10 meters between gNBs horizontally
    gridScenario.SetVerticalBsDistance(10.0);                   // 10 meters between gNBs vertically
    gridScenario.SetBsHeight(10);                               // gNB antenna height: 10 meters
    gridScenario.SetUtHeight(1.5);                              // UE antenna height: 1.5 meters (handheld)
    gridScenario.SetSectorization(GridScenarioHelper::SINGLE);  // Single-sector (omni) gNB
    gridScenario.SetBsNumber(gNbNum);                           // Total number of base stations
    gridScenario.SetUtNumber(ueNumPergNb * gNbNum);             // Total number of UEs in the scenario
    gridScenario.AssignStreams(randomStream);                    // Bind random streams for reproducibility
    gridScenario.CreateScenario();                              // Instantiate all nodes and set positions

    // Separate the UE nodes into two logical groups based on their traffic type
    NodeContainer ueLowLatContainer; // Will carry URLLC (low latency) traffic on port 1234
    NodeContainer ueVoiceContainer;  // Will carry Voice / Best Effort traffic on port 1235

    // Even-indexed UEs become URLLC nodes; odd-indexed UEs become Voice nodes
    for (uint32_t j = 0; j < gridScenario.GetUserTerminals().GetN(); ++j)
    {
        Ptr<Node> ue = gridScenario.GetUserTerminals().Get(j);
        if (j % 2 == 0) ueLowLatContainer.Add(ue);
        else             ueVoiceContainer.Add(ue);
    }

    // ---------------------------------------------------------------
    // NR Stack Setup: EPC Core, Beamforming, Channel Model, Bandwidth Parts
    // ---------------------------------------------------------------

    // Creates the 5G core network (EPC) and connects it to the gNB via a Point-to-Point S1 link
    Ptr<NrPointToPointEpcHelper> nrEpcHelper = CreateObject<NrPointToPointEpcHelper>();
    // Creates the ideal beamforming helper (assumes perfect channel knowledge for beam selection)
    Ptr<IdealBeamformingHelper> idealBeamformingHelper = CreateObject<IdealBeamformingHelper>();
    // Creates the main NR helper that orchestrates device installation, bearer activation, and traces
    Ptr<NrHelper> nrHelper = CreateObject<NrHelper>();

    // Link the beamforming engine and EPC core into the main NR helper
    nrHelper->SetBeamformingHelper(idealBeamformingHelper);
    nrHelper->SetEpcHelper(nrEpcHelper);

    // Container that will hold all Bandwidth Part (BWP) configurations
    BandwidthPartInfoPtrVector allBwps;
    // Helper for constructing CC (Component Carrier) and BWP band configurations
    CcBwpCreator ccBwpCreator;
    // Each band contains exactly one Component Carrier
    const uint8_t numCcPerBand = 1;

    // Define Band 1: 28 GHz center frequency, 50 MHz bandwidth, single CC
    CcBwpCreator::SimpleOperationBandConf bandConf1(centralFrequencyBand1, bandwidthBand1, numCcPerBand);
    OperationBandInfo band1 = ccBwpCreator.CreateOperationBandContiguousCc(bandConf1);
    // Define Band 2: 28.2 GHz center frequency, 50 MHz bandwidth, single CC
    CcBwpCreator::SimpleOperationBandConf bandConf2(centralFrequencyBand2, bandwidthBand2, numCcPerBand);
    OperationBandInfo band2 = ccBwpCreator.CreateOperationBandContiguousCc(bandConf2);

    // Convert total TX power from dBm to linear scale for per-band power splitting
    double x = pow(10, totalTxPower / 10);
    // Start with band 1 bandwidth; will add band 2 if doubleOperationalBand is true
    double totalBandwidth = bandwidthBand1;

    // Create the 3GPP TR 38.901 channel model for Urban Micro (UMi) street canyon scenario
    Ptr<NrChannelHelper> channelHelper = CreateObject<NrChannelHelper>();
    channelHelper->ConfigureFactories("UMi", "Default", "ThreeGpp");

    // Assign channels and collect all BWPs depending on single or dual band configuration
    if (doubleOperationalBand)
    {
        // Assign the 3GPP channel model to both bands simultaneously
        channelHelper->AssignChannelsToBands({band1, band2});
        // Add band 2 bandwidth to the total for power splitting calculations
        totalBandwidth += bandwidthBand2;
        // Collect all BWPs from both bands into the single deployment vector
        allBwps = CcBwpCreator::GetAllBwps({band1, band2});
    }
    else
    {
        // Single band mode: only assign band 1
        channelHelper->AssignChannelsToBands({band1});
        allBwps = CcBwpCreator::GetAllBwps({band1});
    }

    // BWP index 0 is dedicated to URLLC (low latency) traffic
    uint32_t bwpIdForLowLat = 0;
    // BWP index 0 by default; becomes index 1 when dual-band mode is active
    uint32_t bwpIdForVoice = 0;
    if (doubleOperationalBand)
    {
        // In dual-band mode: URLLC uses BWP 0 (band 1), Voice uses BWP 1 (band 2)
        bwpIdForVoice  = 1;
        bwpIdForLowLat = 0;
    }

    // Configure the gNB BWP manager to route URLLC QCI traffic to BWP 0
    nrHelper->SetGnbBwpManagerAlgorithmAttribute("NGBR_LOW_LAT_EMBB", UintegerValue(bwpIdForLowLat));
    // Configure the gNB BWP manager to route Voice QCI traffic to BWP 1
    nrHelper->SetGnbBwpManagerAlgorithmAttribute("GBR_CONV_VOICE",     UintegerValue(bwpIdForVoice));
    // Configure the UE BWP manager to uplink URLLC traffic on BWP 0
    nrHelper->SetUeBwpManagerAlgorithmAttribute("NGBR_LOW_LAT_EMBB",   UintegerValue(bwpIdForLowLat));
    // Configure the UE BWP manager to uplink Voice traffic on BWP 1
    nrHelper->SetUeBwpManagerAlgorithmAttribute("GBR_CONV_VOICE",      UintegerValue(bwpIdForVoice));

    // Install NR network interface cards on the gNB node with all configured BWPs
    NetDeviceContainer gnbNetDev      = nrHelper->InstallGnbDevice(gridScenario.GetBaseStations(), allBwps);
    // Install NR network interface cards on all URLLC UE nodes
    NetDeviceContainer ueLowLatNetDev = nrHelper->InstallUeDevice(ueLowLatContainer, allBwps);
    // Install NR network interface cards on all Voice UE nodes
    NetDeviceContainer ueVoiceNetDev  = nrHelper->InstallUeDevice(ueVoiceContainer,  allBwps);

    // Set numerology (subcarrier spacing) for BWP 0 on the gNB PHY layer
    NrHelper::GetGnbPhy(gnbNetDev.Get(0), 0)->SetAttribute("Numerology", UintegerValue(numerologyBwp1));
    // Set TX power for BWP 0 proportional to its share of total bandwidth
    NrHelper::GetGnbPhy(gnbNetDev.Get(0), 0)->SetAttribute("TxPower",
        DoubleValue(10 * log10((bandwidthBand1 / totalBandwidth) * x)));

    if (doubleOperationalBand)
    {
        // Set numerology for BWP 1 on the gNB PHY layer
        NrHelper::GetGnbPhy(gnbNetDev.Get(0), 1)->SetAttribute("Numerology", UintegerValue(numerologyBwp2));
        // Set TX power for BWP 1 proportional to its share of total bandwidth
        NrHelper::GetGnbPhy(gnbNetDev.Get(0), 1)->SetTxPower(
            10 * log10((bandwidthBand2 / totalBandwidth) * x));
    }

    // Create the remote data server (simulates internet content server)
    // Connected via a 100 Gbps Point-to-Point link with 2500-byte MTU and zero propagation delay
    auto [remoteHost, remoteHostIpv4Address] =
        nrEpcHelper->SetupRemoteHost("100Gb/s", 2500, Seconds(0.000));

    // Install the full TCP/IP protocol stack on all UE nodes
    InternetStackHelper internet;
    internet.Install(gridScenario.GetUserTerminals());

    // Assign IPv4 addresses to URLLC UE interfaces from the EPC DHCP pool
    Ipv4InterfaceContainer ueLowLatIpIface =
        nrEpcHelper->AssignUeIpv4Address(NetDeviceContainer(ueLowLatNetDev));
    // Assign IPv4 addresses to Voice UE interfaces from the EPC DHCP pool
    Ipv4InterfaceContainer ueVoiceIpIface =
        nrEpcHelper->AssignUeIpv4Address(NetDeviceContainer(ueVoiceNetDev));

    // Perform RRC connection and bearer setup: attach each URLLC UE to the nearest gNB
    nrHelper->AttachToClosestGnb(ueLowLatNetDev, gnbNetDev);
    // Perform RRC connection and bearer setup: attach each Voice UE to the nearest gNB
    nrHelper->AttachToClosestGnb(ueVoiceNetDev, gnbNetDev);

    // ---------------------------------------------------------------
    // Application Setup: Install UDP downlink traffic generators
    // ---------------------------------------------------------------

    // Destination UDP port number for URLLC downlink traffic
    uint16_t dlPortLowLat = 1234;
    // Destination UDP port number for Voice downlink traffic
    uint16_t dlPortVoice  = 1235;

    // Container to hold all server-side (receiver) application instances
    ApplicationContainer serverApps;
    // UDP server listening on port 1234 for incoming URLLC packets
    UdpServerHelper dlPacketSinkLowLat(dlPortLowLat);
    // UDP server listening on port 1235 for incoming Voice packets
    UdpServerHelper dlPacketSinkVoice(dlPortVoice);

    // Install the URLLC receiver application on all URLLC UE nodes
    serverApps.Add(dlPacketSinkLowLat.Install(ueLowLatContainer));
    // Install the Voice receiver application on all Voice UE nodes
    serverApps.Add(dlPacketSinkVoice.Install(ueVoiceContainer));

    // Configure URLLC UDP client: generates 100-byte packets at lambdaULL packets/second
    // Inter-packet interval = 1/lambdaULL seconds
    UdpClientHelper dlClientLowLat;
    dlClientLowLat.SetAttribute("MaxPackets", UintegerValue(0xFFFFFFFF));          // Unlimited packets
    dlClientLowLat.SetAttribute("PacketSize", UintegerValue(udpPacketSizeULL));    // 100 bytes each
    dlClientLowLat.SetAttribute("Interval",   TimeValue(Seconds(1.0 / lambdaULL)));// Inter-packet gap

    // Define the EPS bearer QCI for URLLC: NGBR_LOW_LAT_EMBB maps to BWP 0
    NrEpsBearer lowLatBearer(NrEpsBearer::NGBR_LOW_LAT_EMBB);
    // Create a Traffic Flow Template to classify URLLC packets by destination port
    Ptr<NrEpcTft> lowLatTft = Create<NrEpcTft>();
    NrEpcTft::PacketFilter dlpfLowLat;
    dlpfLowLat.localPortStart = dlPortLowLat; // Match packets destined for port 1234
    dlpfLowLat.localPortEnd   = dlPortLowLat;
    lowLatTft->Add(dlpfLowLat);

    // Configure Voice UDP client: generates 1252-byte packets at lambdaBe packets/second
    UdpClientHelper dlClientVoice;
    dlClientVoice.SetAttribute("MaxPackets", UintegerValue(0xFFFFFFFF));          // Unlimited packets
    dlClientVoice.SetAttribute("PacketSize", UintegerValue(udpPacketSizeBe));     // 1252 bytes each
    dlClientVoice.SetAttribute("Interval",   TimeValue(Seconds(1.0 / lambdaBe)));// Inter-packet gap

    // Define the EPS bearer QCI for Voice: GBR_CONV_VOICE maps to BWP 1
    NrEpsBearer voiceBearer(NrEpsBearer::GBR_CONV_VOICE);
    // Create a Traffic Flow Template to classify Voice packets by destination port
    Ptr<NrEpcTft> voiceTft = Create<NrEpcTft>();
    NrEpcTft::PacketFilter dlpfVoice;
    dlpfVoice.localPortStart = dlPortVoice; // Match packets destined for port 1235
    dlpfVoice.localPortEnd   = dlPortVoice;
    voiceTft->Add(dlpfVoice);

    // Container to hold all client-side (transmitter) application instances
    ApplicationContainer clientApps;

    // Install one URLLC UDP client on the remote host for each URLLC UE
    for (uint32_t i = 0; i < ueLowLatContainer.GetN(); ++i)
    {
        Ptr<NetDevice> ueDevice  = ueLowLatNetDev.Get(i);
        Address        ueAddress = ueLowLatIpIface.GetAddress(i);
        // Point the client at this specific UE's IP address and port 1234
        dlClientLowLat.SetAttribute("Remote",
            AddressValue(addressUtils::ConvertToSocketAddress(ueAddress, dlPortLowLat)));
        clientApps.Add(dlClientLowLat.Install(remoteHost));
        // Activate a dedicated EPS bearer so URLLC packets use the correct QoS path
        nrHelper->ActivateDedicatedEpsBearer(ueDevice, lowLatBearer, lowLatTft);
    }

    // Install one Voice UDP client on the remote host for each Voice UE
    for (uint32_t i = 0; i < ueVoiceContainer.GetN(); ++i)
    {
        Ptr<NetDevice> ueDevice  = ueVoiceNetDev.Get(i);
        Address        ueAddress = ueVoiceIpIface.GetAddress(i);
        // Point the client at this specific UE's IP address and port 1235
        dlClientVoice.SetAttribute("Remote",
            AddressValue(addressUtils::ConvertToSocketAddress(ueAddress, dlPortVoice)));
        clientApps.Add(dlClientVoice.Install(remoteHost));
        // Activate a dedicated EPS bearer so Voice packets use the correct QoS path
        nrHelper->ActivateDedicatedEpsBearer(ueDevice, voiceBearer, voiceTft);
    }

    // Schedule all server applications to start receiving at udpAppStartTime (400 ms)
    serverApps.Start(udpAppStartTime);
    // Schedule all client applications to start transmitting at udpAppStartTime (400 ms)
    clientApps.Start(udpAppStartTime);
    // Schedule all server applications to stop at end of simulation (1000 ms)
    serverApps.Stop(simTime);
    // Schedule all client applications to stop at end of simulation (1000 ms)
    clientApps.Stop(simTime);

    // ---------------------------------------------------------------
    // PCAP Captures & ASCII Trace Files
    //
    // PCAP: Creates binary .pcap files for every Point-to-Point
    // interface in the backhaul network (S1 link between gNB and EPC).
    // Open the resulting files in Wireshark to inspect:
    //   - Packet headers (IP, UDP)
    //   - Payload sizes and inter-arrival times
    //   - Retransmissions and drops
    // Output files: 5g_core_network_capture-<nodeId>-<devId>.pcap
    //
    // ASCII Trace: Creates a human-readable text log of every packet
    // event (enqueue, dequeue, drop) on each P2P interface.
    // Open "5g_packet_level_traces.tr" in TraceMetrics for analysis.
    // ---------------------------------------------------------------
    AsciiTraceHelper asciiTrace;
    // A local P2P helper instance is used purely to call the trace-enable methods
    // It does not create new links; it attaches tracers to existing P2P devices
    PointToPointHelper p2pHelper;
    // Enable PCAP capture on all Point-to-Point devices in the simulation
    p2pHelper.EnablePcapAll("5g_core_network_capture", false);
    // Enable ASCII trace logging on all Point-to-Point devices in the simulation
    p2pHelper.EnableAsciiAll(asciiTrace.CreateFileStream("5g_packet_level_traces.tr"));

    // ---------------------------------------------------------------
    // FlowMonitor Configuration
    // Installs a passive monitor on the remote host and all UE nodes.
    // Tracks per-flow: rxPackets, txPackets, delaySum, jitterSum, rxBytes.
    // ---------------------------------------------------------------
    FlowMonitorHelper flowmonHelper;
    NodeContainer endpointNodes;
    endpointNodes.Add(remoteHost);                            // Monitor traffic leaving the server
    endpointNodes.Add(gridScenario.GetUserTerminals());       // Monitor traffic arriving at UEs
    Ptr<ns3::FlowMonitor> monitor = flowmonHelper.Install(endpointNodes);

    // ---------------------------------------------------------------
    // Run Simulation
    // ---------------------------------------------------------------

    // Set the hard stop time for the discrete event scheduler
    Simulator::Stop(simTime);
    // Hand control to the NS3 event scheduler; blocks until simTime is reached
    Simulator::Run();

    // ---------------------------------------------------------------
    // Post-Simulation: Parse Flow Statistics and Export Data
    // ---------------------------------------------------------------

    // Sweep all flows and mark any packets still in transit as lost
    monitor->CheckForLostPackets();
    // Get the IPv4 5-tuple classifier to map flow IDs to source/destination addresses
    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(flowmonHelper.GetClassifier());
    // Get the complete map of flow ID -> flow statistics
    FlowMonitor::FlowStatsContainer stats = monitor->GetFlowStats();

    // ---------------------------------------------------------------
    // GNU Plot Data File: simulation_data.dat
    //
    // This file stores one row per flow per simulation run.
    // Each row contains: FlowID, Offered(Mbps), Carried(Mbps), Delay(ms), Jitter(ms), Port
    //
    // To generate the full GNU plot curves, run the simulation
    // multiple times with increasing lambda values and collect rows:
    //   ./ns3 run "cttc-nr-demo --lambdaUll=1000  --lambdaBe=1000"
    //   ./ns3 run "cttc-nr-demo --lambdaUll=5000  --lambdaBe=5000"
    //   ./ns3 run "cttc-nr-demo --lambdaUll=10000 --lambdaBe=10000"
    //   ./ns3 run "cttc-nr-demo --lambdaUll=50000 --lambdaBe=50000"
    //
    // Then use gnuplot with the .plt scripts to draw:
    //   Plot 1: Offered Traffic vs. Carried Traffic  (Saturation Curve)
    //   Plot 2: Offered Traffic vs. Mean Delay       (Knee Curve)
    //   Plot 3: Carried Traffic vs. Mean Delay       (Hook / Stress Curve)
    //   Plot 4: Flow 1 vs. Flow 2 Delay Profiles     (QoS Validation)
    //   Plot 5: Mean Delay vs. Throughput            (System Loading Curve)
    // ---------------------------------------------------------------
    std::ofstream dataFile;
    // Open the data file fresh each run (trunc clears previous content)
    dataFile.open("simulation_data.dat", std::ofstream::out | std::ofstream::trunc);
    if (!dataFile.is_open())
    {
        std::cerr << "Fatal Error: Can't write output simulation matrix dataset!" << std::endl;
        return 1;
    }

    // Write the column header line for easy identification in gnuplot and text editors
    dataFile << "# FlowID Offered(Mbps) Carried(Mbps) Delay(ms) Jitter(ms) Port\n";
    // Force fixed-point decimal notation in the file (no scientific notation)
    dataFile.setf(std::ios_base::fixed);

    // Accumulators for computing mean throughput and mean delay across all active flows
    double averageFlowThroughput = 0.0;
    double averageFlowDelay      = 0.0;
    // Active data transmission window: from app start to sim end
    double flowDuration = (simTime - udpAppStartTime).GetSeconds();

    // Force fixed decimal point notation in terminal output as well
    std::cout << std::fixed;

    // Iterate over every flow detected by the FlowMonitor
    for (auto i = stats.begin(); i != stats.end(); ++i)
    {
        // Retrieve the 5-tuple (src IP, src port, dst IP, dst port, protocol) for this flow
        Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow(i->first);

        // Decode protocol number to human-readable string
        std::string protoStr = "UNKNOWN";
        if (t.protocol == 6)  protoStr = "TCP";
        if (t.protocol == 17) protoStr = "UDP";

        // Calculate carried throughput: bytes actually received converted to Megabits/second
        double throughput  = i->second.rxBytes * 8.0 / flowDuration / 1e6;
        // Calculate offered traffic: bytes injected by the sender converted to Megabits/second
        double offeredRate = i->second.txBytes * 8.0 / flowDuration / 1e6;
        // Calculate mean end-to-end delay in milliseconds (guard against zero received packets)
        double meanDelay   = (i->second.rxPackets > 0)
                             ? (1000 * i->second.delaySum.GetSeconds() / i->second.rxPackets)
                             : 0.0;
        // Calculate mean jitter in milliseconds (variation in inter-packet arrival time)
        double meanJitter  = (i->second.rxPackets > 0)
                             ? (1000 * i->second.jitterSum.GetSeconds() / i->second.rxPackets)
                             : 0.0;

        // Write one data row to simulation_data.dat
        // Columns: FlowID | Offered(Mbps) | Carried(Mbps) | Delay(ms) | Jitter(ms) | DstPort
        // Port 1234 = URLLC (Flow 1), Port 1235 = Voice (Flow 2)
        dataFile << i->first      << " "
                 << offeredRate   << " "
                 << throughput    << " "
                 << meanDelay     << " "
                 << meanJitter    << " "
                 << t.destinationPort << "\n";

        // Print the full per-flow summary to the terminal in the standard NS3 format
        std::cout << "Flow " << i->first
                  << " (" << t.sourceAddress << ":" << t.sourcePort
                  << " -> " << t.destinationAddress << ":" << t.destinationPort
                  << ") proto " << protoStr << "\n"
                  << "  Tx Packets: " << i->second.txPackets << "\n"
                  << "  Tx Bytes:   " << i->second.txBytes   << "\n"
                  << "  TxOffered:  " << offeredRate          << " Mbps\n"
                  << "  Rx Bytes:   " << i->second.rxBytes   << "\n"
                  << "  Throughput: " << throughput           << " Mbps\n"
                  << "  Mean delay:  " << meanDelay           << " ms\n"
                  << "  Mean jitter:  " << meanJitter         << " ms\n"
                  << "  Rx Packets: " << i->second.rxPackets  << "\n";

        // Accumulate throughput and delay only for flows that actually received packets
        if (i->second.rxPackets > 0)
        {
            averageFlowThroughput += throughput;
            averageFlowDelay      += meanDelay;
        }
    }

    // Compute the mean throughput and mean delay across all flows by dividing by flow count
    double meanFlowThroughput = averageFlowThroughput / stats.size();
    double meanFlowDelay      = averageFlowDelay      / stats.size();

    // Print the final aggregate summary metrics to the terminal
    std::cout << "\n\n  Mean flow throughput: " << meanFlowThroughput << "\n";
    std::cout << "  Mean flow delay: "          << meanFlowDelay      << "\n\n";

    // Flush and close the data file before simulation teardown
    dataFile.close();

    // Release all simulation memory: nodes, channels, applications, and event queues
    Simulator::Destroy();
    return EXIT_SUCCESS;
}
