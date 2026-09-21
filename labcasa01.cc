/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 * Changed by : Claudia Jacy Barenco Abbas 
 */

#include <fstream>
#include <vector>
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-helper.h"              //Para uso do FlowMonitor
#include "ns3/flow-monitor.h"
#include "ns3/ipv4-flow-classifier.h"             //Para classificador do fluxo
#include "ns3/gnuplot.h"                          //Para GnuPlot
#include "ns3/ipv4-l3-protocol.h"
#include "ns3/traffic-control-module.h"

// Network Topology
// 
//       n0 --------\
//                   \
//                    r0 ======== r1 -------- n2
//                   /             \
//       n1 --------/               \-------- n3
//
//              n0 -> n2
//              n1 -> n3       

using namespace ns3;


NS_LOG_COMPONENT_DEFINE ("UDPGargalo");

// datasets (novo)
Gnuplot2dDataset datasetNode0;
Gnuplot2dDataset datasetNode1;
Gnuplot2dDataset datasetR0;

std::ofstream saida;

// funções pra os novos datasets (novo)
void
P2PTXQueueNode0(uint32_t oldValue, uint32_t newValue){
  double time = Simulator::Now().GetSeconds();

  datasetNode0.Add(time, newValue);
  std::cout << "Fila Node 0: " << oldValue << "->" << newValue << "\n";

  saida << time << ";Node0;" << oldValue << ";" << newValue << "\n";
}

void
P2PTXQueueNode1(uint32_t oldValue, uint32_t newValue){
  double time = Simulator::Now().GetSeconds();

  datasetNode1.Add(time, newValue);
  std::cout << "Fila Node 1: " << oldValue << "->" << newValue << "\n";

  saida << time << ";Node1;" << oldValue << ";" << newValue << "\n";
}

void
P2PTXQueueR0(uint32_t oldValue, uint32_t newValue){
  double time = Simulator::Now().GetSeconds();

  datasetR0.Add(time, newValue);
  std::cout << "Fila R0: " << oldValue << "->" << newValue << "\n";

  saida << time << ";R0;" << oldValue << ";" << newValue << "\n";
}


void 
Create2DPlotFile (Gnuplot2dDataset GnuDataset, std::string fileName, std::string plotTitle, std::string dataTitle, std::string xLegend,
std::string yLegend, std::string xRange, std::string yRange) {
  std::string fileNameWithNoExtension = fileName;
  std::string graphicsFileName  = fileNameWithNoExtension + ".png";
  std::string plotFileName = fileNameWithNoExtension + ".plt";

  // Instantiate the plot and set its title.
  Gnuplot plot (graphicsFileName);
  plot.SetTitle (plotTitle);

  // Make the graphics file, which the plot file will create when it
  // is used with Gnuplot, be a PNG file.
  plot.SetTerminal ("png");

  // Set the labels for each axis.
  plot.SetLegend (xLegend, yLegend);

  // Set the range for the x axis.
  plot.AppendExtra ("set xrange "+xRange);

  // Set the range for the y axis.
  plot.AppendExtra ("set yrange "+yRange);

  // Instantiate the dataset1, set its title, and make the points be
  // plotted along with connecting lines.
  GnuDataset.SetTitle (dataTitle);
  GnuDataset.SetStyle (Gnuplot2dDataset::STEPS);

  // Add the dataset1 to the plot.
  plot.AddDataset (GnuDataset);

  // Open the plot file.
  std::ofstream plotFile (plotFileName.c_str());

  // Write the plot file.
  plot.GenerateOutput (plotFile);

  // Close the plot file.
  plotFile.close ();
}

int
main (int argc, char *argv[])
{
  

  saida.open("/home/ns3/ns-allinone-3.33/ns-3.33/LABCASA01.csv");


  // Parse de Comandos (novo)
  std::string DataRate="2Mbps";
  std::string Delay="48ms";


  // tempo da simulacao (novo)
  uint32_t time = 25;
  uint32_t nPackets=1000000000;
  uint32_t MaxPacketSize = 1470;
  
  CommandLine cmd;  

  // Alteracao do Numero de pacotes a serem transmitidos
  cmd.AddValue("nPackets","Numero de pacotes para enviar no echo.",nPackets);

  // Alteracao da Taxa de Dados na Camada de Enlace  
  cmd.AddValue("DataRate","Taxa de dados no enlace Ponto a Ponto Backbone.",DataRate);
  cmd.AddValue("Delay","Atraso de Propagacao no enlace Ponto a Ponto Backbone.",Delay);
  cmd.AddValue("MaxPacketSize","Tamanho maximo dos pacotes.",MaxPacketSize);

  cmd.Parse (argc, argv);

  Time::SetResolution (Time::NS); 

  // Cria os nos (modificado)
  NodeContainer n0,n1,r0,r1,n2,n3;
  n0.Create(1);
  n1.Create(1);
  r0.Create(1);
  r1.Create(1);
  n2.Create(1);
  n3.Create(1);

  // Define os canais (novo)
  PointToPointHelper accessLink, bottleneckLink;
  
  accessLink.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
  accessLink.SetChannelAttribute ("Delay", StringValue ("1ms"));
  
  bottleneckLink.SetDeviceAttribute ("DataRate", StringValue ("2Mbps"));
  bottleneckLink.SetChannelAttribute ("Delay", StringValue ("48ms"));
  
  // Define os devices -> instalacao dos enlaces nos nos (novo)
  NetDeviceContainer devicesAccessLink0, devicesAccessLink1;
  NetDeviceContainer devicesBottleneckLink;
  NetDeviceContainer devicesAccessLink2, devicesAccessLink3;
  
  devicesAccessLink0 = accessLink.Install(n0.Get(0), r0.Get(0));
  devicesAccessLink1 = accessLink.Install(n1.Get(0), r0.Get(0));
  
  devicesBottleneckLink = bottleneckLink.Install(r0.Get(0), r1.Get(0));
  
  devicesAccessLink2 = accessLink.Install(r1.Get(0), n2.Get(0));
  devicesAccessLink3 = accessLink.Install(r1.Get(0), n3.Get(0));

  InternetStackHelper stack;
  stack.InstallAll();

  // Cria interfaces -> Atribuicao dos enderecos IP em devices (novo)
  Ipv4AddressHelper address;
  
  address.SetBase ("192.168.0.0", "255.255.255.0");
  Ipv4InterfaceContainer interfacesAccessLink0 = address.Assign (devicesAccessLink0);
  
  address.SetBase ("192.169.0.0", "255.255.255.0");
  Ipv4InterfaceContainer interfacesAccessLink1 = address.Assign (devicesAccessLink1);
  
  address.SetBase ("192.170.0.0", "255.255.255.0");
  Ipv4InterfaceContainer interfacesBottleneck = address.Assign (devicesBottleneckLink);
  
  address.SetBase ("192.171.0.0", "255.255.255.0");
  Ipv4InterfaceContainer interfacesAccessLink2 = address.Assign (devicesAccessLink2);
  
  address.SetBase ("192.172.0.0", "255.255.255.0");
  Ipv4InterfaceContainer interfacesAccessLink3 = address.Assign (devicesAccessLink3);
  
  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  // Cria aplicacoes servidoras nos nos 2 e 3, porta 4444 (antiga Cria aplicacao servidora no no 3, porta 4000) (novo)
  uint16_t port = 4444;
  
  UdpServerHelper server1 (port);
  ApplicationContainer apps = server1.Install (n2.Get (0));
  apps.Start (Seconds (0.0));
  apps.Stop (Seconds (time));
  
  UdpServerHelper server2 (port);
  apps = server2.Install (n3.Get (0));
  apps.Start (Seconds (0.0));
  apps.Stop (Seconds (time));
  
  // Cria duas aplicacoes clientes (novo)
  uint32_t maxPacketCount = nPackets;
  
  UdpEchoClientHelper client1 (interfacesAccessLink2.GetAddress (1), port);
  client1.SetAttribute ("MaxPackets", UintegerValue (maxPacketCount));
  client1.SetAttribute ("Interval", TimeValue (Seconds (0.0065)));
  client1.SetAttribute ("PacketSize", UintegerValue (1470));
  apps = client1.Install (n0.Get (0));
  apps.Start (Seconds (1.0));
  apps.Stop (Seconds (time));
  
  UdpEchoClientHelper client2 (interfacesAccessLink3.GetAddress (1), port);
  client2.SetAttribute ("MaxPackets", UintegerValue (maxPacketCount));
  client2.SetAttribute ("Interval", TimeValue (Seconds (0.005)));
  client2.SetAttribute ("PacketSize", UintegerValue (1470));
  apps = client2.Install (n1.Get (0));
  apps.Start (Seconds (2.0));
  apps.Stop (Seconds (time));

  // P2P TX Queue Tracing (novo)
  
  // fila do node 0 (novo)
  Config::ConnectWithoutContext(
    "/NodeList/0/DeviceList/0/$ns3::PointToPointNetDevice/TxQueue/PacketsInQueue",
    MakeCallback(&P2PTXQueueNode0));
  
  // fila para o node 1 (novo)
  Config::ConnectWithoutContext(
    "/NodeList/1/DeviceList/0/$ns3::PointToPointNetDevice/TxQueue/PacketsInQueue",
    MakeCallback(&P2PTXQueueNode1));
  
  // fila para o R0 no enlace do gargalo (novo)
  Config::ConnectWithoutContext(
    "/NodeList/2/DeviceList/2/$ns3::PointToPointNetDevice/TxQueue/PacketsInQueue",
    MakeCallback(&P2PTXQueueR0));

  // Habilita rastreamento de trafego em formato ASCII (novo)
  AsciiTraceHelper ascii;
  accessLink.EnableAsciiAll(ascii.CreateFileStream("LABCASA01-access.tr"));
  bottleneckLink.EnableAsciiAll(ascii.CreateFileStream("LABCASA01-bottleneck.tr"));

  // Habilita rastreamento de trafego em formato PCAP
  accessLink.EnablePcap ("LABCASA01-Flow1", devicesAccessLink2.Get(1));
  accessLink.EnablePcap ("LABCASA01-Flow2", devicesAccessLink3.Get(1));

  // Instala FlowMonitor em todos os nos 
  Ptr<FlowMonitor> flowMonitor;
  FlowMonitorHelper flowHelper;
  flowMonitor = flowHelper.InstallAll ();

  // Define tempo de simulacao 
  Simulator::Stop (Seconds (time));

  // Executa simulacao
  Simulator::Run ();

  flowMonitor->CheckForLostPackets ();

  // Escreve estatisticas dos fluxos em um arquivo XML 
  flowMonitor->SerializeToXmlFile("LABCASA01.xml", true, true);

  // Mostra estatisticas por fluxo
  Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier> (flowHelper.GetClassifier ());
  std::map<FlowId, FlowMonitor::FlowStats> stats = flowMonitor->GetFlowStats ();
  
  for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin (); i != stats.end (); ++i)
    {
      Ipv4FlowClassifier::FiveTuple t = classifier->FindFlow (i->first);
      std::cout << "Flow " << i->first << " (" << t.sourceAddress << ":" << t.sourcePort << " -> "<< t.destinationAddress << ":" << t.destinationPort << ")\n";
      std::cout << "  Tx Pacotes: " << i->second.txPackets << "\n";
      std::cout << "  Tx Bytes:   " << i->second.txBytes << "\n";
      std::cout << "  Tx Taxa de bits media:  " << ((i->second.txBytes * 8.0)/((i->second.timeLastTxPacket.GetSeconds()-i->second.timeFirstTxPacket.GetSeconds())))  << " bps\n";
      std::cout << "  Rx Pacotes: " << i->second.rxPackets << "\n";
      std::cout << "  Rx Bytes:   " << i->second.rxBytes << "\n";
      std::cout << "  Rx Taxa de bits media: " << ((i->second.rxBytes * 8.0)/ ((i->second.timeLastRxPacket.GetSeconds()-i->second.timeFirstRxPacket.GetSeconds())))  << " bps\n";
      std::cout << "  Throughput medio (simulacao): " << (i->second.rxBytes * 8.0)/time << " bps\n";
      std::cout << "  Atraso medio: " << i->second.delaySum.GetSeconds()/i->second.rxPackets << " s\n";
      std::cout << "  Jitter medio: " << 1000 * (i->second.jitterSum.GetSeconds()/(i->second.rxPackets -1)) << " ms\n";
      std::cout << "  Numero de pacotes perdidos: " << i->second.lostPackets << "\n";

    }

  // novos create2Dplot file (novo)
Create2DPlotFile (datasetNode0,
  "LABCASA01FilaNode0", "Tamanho da Fila - Node 0", "Node 0", "Tempo de Simulacao (s)", "Numero de pacotes na fila", "[0:25]", "[0:100]");

Create2DPlotFile (datasetNode1,
  "LABCASA01FilaNode1", "Tamanho da Fila - Node 1", "Node 1", "Tempo de Simulacao (s)", "Numero de pacotes na fila", "[0:25]", "[0:100]");

Create2DPlotFile (datasetR0,
  "LABCASA01FilaR0", "Tamanho da Fila - R0", "R0", "Tempo de Simulacao (s)", "Numero de pacotes na fila", "[0:25]", "[0:100]");
  
  Simulator::Destroy ();

  saida.close();

  return 0;
}
