#ifndef _UDP_SENDER_UTILS_H_
#define _UDP_SENDER_UTILS_H_

#include <rte_ethdev.h>
#include <rte_ether.h>


int find_port_by_mac(const struct rte_ether_addr *mac);
void print_link_status(uint16_t port_id);
void mempool_stat(struct rte_mempool *mbuf_pool);
void fill_packet(struct rte_mbuf *pkt, uint16_t port_id, char *payload_str);


#endif
