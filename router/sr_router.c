/**********************************************************************
 * file:  sr_router.c
 * date:  Mon Feb 18 12:50:42 PST 2002
 * Contact: casado@stanford.edu
 *
 * Description:
 *
 * This file contains all the functions that interact directly
 * with the routing table, as well as the main entry method
 * for routing.
 *
 **********************************************************************/

#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>


#include "sr_if.h"
#include "sr_rt.h"
#include "sr_router.h"
#include "sr_protocol.h"
#include "sr_arpcache.h"
#include "sr_utils.h"

/*---------------------------------------------------------------------
 * Method: sr_init(void)
 * Scope:  Global
 *
 * Initialize the routing subsystem
 *
 *---------------------------------------------------------------------*/

void sr_init(struct sr_instance* sr)
{
    /* REQUIRES */
    assert(sr);

    /* Initialize cache and cache cleanup thread */
    sr_arpcache_init(&(sr->cache));

    pthread_attr_init(&(sr->attr));
    pthread_attr_setdetachstate(&(sr->attr), PTHREAD_CREATE_JOINABLE);
    pthread_attr_setscope(&(sr->attr), PTHREAD_SCOPE_SYSTEM);
    pthread_attr_setscope(&(sr->attr), PTHREAD_SCOPE_SYSTEM);
    pthread_t thread;

    pthread_create(&thread, &(sr->attr), sr_arpcache_timeout, sr);
    
    /* Add initialization code here! */

} /* -- sr_init -- */

/*---------------------------------------------------------------------
 * Method: sr_handlepacket(uint8_t* p,char* interface)
 * Scope:  Global
 *
 * This method is called each time the router receives a packet on the
 * interface.  The packet buffer, the packet length and the receiving
 * interface are passed in as parameters. The packet is complete with
 * ethernet headers.
 *
 * Note: Both the packet buffer and the character's memory are handled
 * by sr_vns_comm.c that means do NOT delete either.  Make a copy of the
 * packet instead if you intend to keep it around beyond the scope of
 * the method call.
 *
 *---------------------------------------------------------------------*/

void sr_handlepacket(struct sr_instance* sr,
        uint8_t * packet/* lent */,
        unsigned int len,
        char* interface/* lent */)
{
  /* REQUIRES */
  assert(sr);
  assert(packet);
  assert(interface);

  printf("*** -> Received packet of length %d \n",len);

  struct sr_ethernet_hdr *eth_hdr = (struct sr_ethernet_hdr *) packet;

  uint16_t eth_type = ntohs(eth_hdr->ether_type);

  /*Determine packet type*/
  if (eth_type == ethertype_arp) {
      printf("Packet is ARP\n");

      struct sr_arp_hdr *arp_hdr = (struct sr_arp_hdr *)(packet + sizeof(struct sr_ethernet_hdr));

      if (ntohs(arp_hdr->ar_op) == 1) {
        printf("ARP Request\n");
        /*handle req*/

        struct sr_arp_hdr *arp_hdr = (struct sr_arp_hdr *)(packet + sizeof(struct sr_ethernet_hdr));

        uint16_t opcode = ntohs(arp_hdr->ar_op);

        if (opcode == arp_op_request) {
            printf("ARP Request received\n");

            struct sr_if *iface = sr_get_interface(sr, interface);
            if (iface && arp_hdr->ar_tip == iface->ip) {

              uint8_t *reply = malloc(len);
              struct sr_ethernet_hdr *eth_reply = (struct sr_ethernet_hdr *)reply;
              struct sr_arp_hdr *arp_reply = (struct sr_arp_hdr *)(reply + sizeof(struct sr_ethernet_hdr));

              memcpy(eth_reply->ether_dhost, eth_hdr->ether_shost, ETHER_ADDR_LEN);
              memcpy(eth_reply->ether_shost, iface->addr, ETHER_ADDR_LEN);
              eth_reply->ether_type = htons(ethertype_arp);

              arp_reply->ar_hrd = htons(arp_hrd_ethernet);
              arp_reply->ar_pro = htons(ethertype_ip);
              arp_reply->ar_hln = ETHER_ADDR_LEN;
              arp_reply->ar_pln = 4;
              arp_reply->ar_op = htons(arp_op_reply);
              memcpy(arp_reply->ar_sha, iface->addr, ETHER_ADDR_LEN);
              arp_reply->ar_sip = iface->ip;
              memcpy(arp_reply->ar_tha, arp_hdr->ar_sha, ETHER_ADDR_LEN);
              arp_reply->ar_tip = arp_hdr->ar_sip;

              sr_send_packet(sr, reply, len, interface);
              free(reply);
            } 
        }
      }
      
      else if (ntohs(arp_hdr->ar_op) == 2) {
        printf("ARP Reply\n");
        /*handle reply, go to cache?*/

        /*sr_arpcache_insert(&(sr->cache), arp_hdr->ar_sha, arp_hdr->ar_sip);*/
      } 
  }
  

  else if (eth_type == ethertype_ip) {
      printf("Packet is IP\n");
  } 

  else {
      printf("Unknown type\n");
  }

}/* end sr_ForwardPacket */

