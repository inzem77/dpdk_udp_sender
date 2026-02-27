#include <stdio.h>
#include "udp_sender_utils.h"


#define SRC_IP   ((192 << 24) | (168 << 16) | (0 << 8) | 100)   // 192.168.0.100
#define DST_IP   ((192 << 24) | (168 << 16) | (0 << 8) | 101)   // 192.168.0.101
#define SRC_PORT 5000
#define DST_PORT 5000
#define SRC_MAC {0xE0, 0xD5, 0x5E, 0x4F, 0x7E, 0xB0} //e0:d5:5e:4f:7e:b0 Realtec enp7s0
#define DST_MAC {0xC4, 0x62, 0x37, 0x0C, 0x52, 0x11} //C4:62:37:0C:52:11 Intell enp4s0
//#define DST_MAC {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF} //0xE0:D5:5E:4F:7E:B0


int find_port_by_mac(const struct rte_ether_addr *mac)
{
    uint16_t port_id;
    struct rte_ether_addr port_mac;
    RTE_ETH_FOREACH_DEV(port_id) {
        rte_eth_macaddr_get(port_id, &port_mac);
        if (memcmp(mac->addr_bytes, port_mac.addr_bytes, RTE_ETHER_ADDR_LEN) == 0)
            return port_id;
    }
    return -1;
}

void print_link_status(uint16_t port_id)
{
    struct rte_eth_link link;
    int ret=0;

    ret = rte_eth_link_get_nowait(port_id, &link);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Link status down or other error  %u\n", ret);
    if (link.link_status == RTE_ETH_LINK_UP) {
        printf("Порт %u: линк UP, скорость %u Mbps, %s duplex\n",
               port_id, link.link_speed,
               (link.link_duplex == RTE_ETH_LINK_FULL_DUPLEX) ? "full" : "half");
    } else {
        printf("Порт %u: линк DOWN\n", port_id);
    }
}

void mempool_stat(struct rte_mempool *mbuf_pool)
{
    printf("Size of an element mbuf_pool->elt_size=%u, "
           "Number of populated objects mbuf_pool->populated_size=%u, "
           "Number of memory chunks mbuf_pool->nb_mem_chunks=%u \n",
           mbuf_pool->elt_size, mbuf_pool->populated_size, mbuf_pool->nb_mem_chunks);

}
void fill_packet(struct rte_mbuf *pkt, uint16_t port_id, char *payload_str)
{
    struct rte_ether_hdr *eth_hdr;
    struct rte_ipv4_hdr *ip_hdr;
    struct rte_udp_hdr *udp_hdr;
    uint16_t pkt_data_len=0; // длина полезных данных (байт)
    char *payload;
    uint8_t src_mac[] = SRC_MAC;
    uint8_t dst_mac[] = DST_MAC;

    pkt_data_len = strlen(payload_str);

    // ---- адреса заголовков и данных Ethernet, IP, UDP,payload
    eth_hdr = rte_pktmbuf_mtod(pkt, struct rte_ether_hdr *);
    ip_hdr = (struct rte_ipv4_hdr *)(eth_hdr + 1);
    udp_hdr = (struct rte_udp_hdr *)(ip_hdr + 1);
    payload = (char *)(udp_hdr + 1);

    // -------- Заполняем Ethernet-заголовок
    memcpy(eth_hdr->dst_addr.addr_bytes, dst_mac, RTE_ETHER_ADDR_LEN); // FF:FF:FF:FF:FF:FF
    /*printf("eth_hdr->dst_addr.addr_bytes=");
    for(int i=0; i<RTE_ETHER_ADDR_LEN; i++)
        printf("%hhx:", eth_hdr->dst_addr.addr_bytes[i]);
    printf("\n");*/

    memcpy(eth_hdr->src_addr.addr_bytes, src_mac, RTE_ETHER_ADDR_LEN); // будет заменено NIC?
    /*printf("eth_hdr->src_addr.addr_bytes=");
    for(int i=0; i<RTE_ETHER_ADDR_LEN; i++)
        printf("%hhx:", eth_hdr->src_addr.addr_bytes[i]);
    printf("\n");*/
    /*port_id = find_port_by_mac(&eth_hdr->src_addr);
    if (port_id < 0)
        rte_exit(EXIT_FAILURE, "Порт с MAC src_mac не найден\n");

    printf("Найден порт %u с src_mac \n", port_id);*/

    // Для реального использования лучше установить свой MAC или использовать MAC порта
    rte_eth_macaddr_get(port_id, &eth_hdr->src_addr); // TODO сделать проверку
    eth_hdr->ether_type = rte_cpu_to_be_16(RTE_ETHER_TYPE_IPV4);

    // ------------ Заполняем IPv4-заголовок
    ip_hdr->version_ihl = 0x45; // (0100 0101), где 0100 - ipV4, 0101 - 5 длина заголовка 5 слов(20 байт)
    ip_hdr->type_of_service = 0;
    ip_hdr->total_length = rte_cpu_to_be_16(sizeof(struct rte_ipv4_hdr) +
                                             sizeof(struct rte_udp_hdr) +
                                             pkt_data_len);
    ip_hdr->packet_id = 0;
    ip_hdr->fragment_offset = 0;
    ip_hdr->time_to_live = 64;
    ip_hdr->next_proto_id = IPPROTO_UDP;
    ip_hdr->src_addr = rte_cpu_to_be_32(SRC_IP);
    ip_hdr->dst_addr = rte_cpu_to_be_32(DST_IP);
    ip_hdr->hdr_checksum = 0; // TODO
    ip_hdr->hdr_checksum = rte_ipv4_cksum(ip_hdr);//0; // увеличивакет на 30% быстродействие

    // --- Заполняем UDP-заголовок
    udp_hdr->src_port = rte_cpu_to_be_16(SRC_PORT);
    udp_hdr->dst_port = rte_cpu_to_be_16(DST_PORT);
    udp_hdr->dgram_len = rte_cpu_to_be_16(sizeof(struct rte_udp_hdr) + pkt_data_len);
    udp_hdr->dgram_cksum = 0; // для UDP поверх IPv4 контрольная сумма необязательна

    // Заполняем payload
    strcpy(payload, payload_str);

    // Устанавливаем длину пакета в mbuf
    pkt->pkt_len = pkt->data_len = (sizeof(struct rte_ether_hdr) +
                                     sizeof(struct rte_ipv4_hdr) +
                                     sizeof(struct rte_udp_hdr) +
                                     pkt_data_len);
}
