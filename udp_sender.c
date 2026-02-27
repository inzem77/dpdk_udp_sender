#include <stdint.h>
#include <string.h>
#include <math.h>
#include <rte_eal.h>
#include <rte_ethdev.h>
#include <rte_mbuf.h>
#include <rte_ip.h>
#include <rte_udp.h>
#include <rte_ether.h>
#include "udp_sender_utils.h"

#define RX_RING_SIZE 128
#define TX_RING_SIZE 4096 // если больше, то ошибка
#define NUM_MBUFS 65535 //8192
#define MBUF_CACHE_SIZE 512 // это значение больше не ставить, ошибка
#define PORT_ID 0               // номер порта DPDK
#define TOTAL_MSG_FOR_SEND 1000000
#define BURST_SIZE 128


static const struct rte_eth_conf port_conf_default = {
    .rxmode = { .max_lro_pkt_size = RTE_ETHER_MAX_LEN }
};

int main(int argc, char *argv[]) {
    int ret;
    unsigned nb_ports;
    struct rte_mempool *mbuf_pool;
    struct rte_eth_dev_info dev_info;
    struct rte_eth_txconf txq_conf;
    struct rte_eth_stats stats;
    struct rte_eth_link link;

    // Инициализация Environment Abstraction Layer
    ret = rte_eal_init(argc, argv);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Ошибка инициализации EAL\n");
    argc -= ret;
    argv += ret;

    // Проверка доступных портов
    nb_ports = rte_eth_dev_count_avail();
    if (nb_ports == 0)
        rte_exit(EXIT_FAILURE, "Нет доступных портов DPDK\n");

    // ----------- Создание mempool для mbuf'ов -------------
    mbuf_pool = rte_pktmbuf_pool_create("MBUF_POOL", NUM_MBUFS,
                                        MBUF_CACHE_SIZE, 0,
                                        RTE_MBUF_DEFAULT_BUF_SIZE, //2048+128
                                        rte_socket_id());
    if (mbuf_pool == NULL)
        rte_exit(EXIT_FAILURE, "Не удалось создать mempool\n");

    mempool_stat(mbuf_pool);

    // ------------------- Конфигурация порта --------------------
    ret = rte_eth_dev_configure(PORT_ID, 1, 1, &port_conf_default);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Не удалось сконфигурировать порт %u\n", PORT_ID);

    // -------------- Настройка очереди ) ------------
    ret = rte_eth_rx_queue_setup(PORT_ID, 0, RX_RING_SIZE,
                                  rte_eth_dev_socket_id(PORT_ID),
                                  NULL, mbuf_pool);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Не удалось настроить RX очередь\n");

    // Получаем информацию об устройстве для стандартных настроек TX
    if (rte_eth_dev_info_get(PORT_ID, &dev_info)!=0){
        rte_exit(EXIT_FAILURE, "Не удалось получить настройки TX\n");
    }
    txq_conf = dev_info.default_txconf;
    txq_conf.tx_free_thresh = BURST_SIZE; //

    ret = rte_eth_tx_queue_setup(PORT_ID, 0, TX_RING_SIZE,
                                  rte_eth_dev_socket_id(PORT_ID),
                                  &txq_conf);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Не удалось настроить TX очередь\n");

    // -------------- Запуск порта -------------
    ret = rte_eth_dev_start(PORT_ID);
    if (ret < 0)
        rte_exit(EXIT_FAILURE, "Не удалось запустить порт %u\n", PORT_ID);

    // поднимаем линк
     ret = rte_eth_dev_set_link_up(PORT_ID);
     if (ret < 0)
         rte_exit(EXIT_FAILURE, "Error code of the driver device link up function %d\n", ret);

     // Ожидание линка до 10 секунд
     printf("Ожидание линка...\n");
     for (int wait = 0; wait < 100; wait++) {
         ret = rte_eth_link_get_nowait(PORT_ID, &link);
         if(ret < 0)
             rte_exit(EXIT_FAILURE, "Retrieve the link status error: %u\n", ret);
         if (link.link_status == RTE_ETH_LINK_UP) {
             print_link_status(PORT_ID);
             break;
         }
         rte_delay_ms(100);
     }
     if (link.link_status != RTE_ETH_LINK_UP) {
         printf("ВНИМАНИЕ: Линк на порту %u так и не поднялся после 10 секунд.\n", PORT_ID);
         printf("Попробуем отправить пакет, но он может не уйти.\n");
     }

    if (link.link_status == RTE_ETH_LINK_DOWN) {
        printf("ВНИМАНИЕ: Линк на порту %u опущен (кабель не подключён?)\n", PORT_ID);
    } else {
        printf("Линк на порту %u поднят, скорость %u Mbps\n", PORT_ID, link.link_speed);
    }


    // ========================= Формирование и отправка пакета =========================
    //char *payload = "{\"message\":\"Hello from DPDK\"}";
    char *payload = "bla bla {\"message\":\" 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 39 40 41 42 43 44 45 46 47 48 49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95 96 97 98 99 100 101 102 103 104 105 106 107 108 109 110 111 112 113 114 115 116 117 118 119 120 121 122 123 124 125 126 127 128 129 130 131 132 133 134 135 136 137 138 139 140 141 142 143 144 145 146 147 148 149 150 151 152 153 154 155 156 157 158 159 160 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 177 178 179 180 181 182 183 184 185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200 201 202 203 204 205 206 207 208 209 210 211 212 213 214 215 216 217 218 219 220 221 222 223 224 225 226 227 228 229 230 231 232 233 234 235 236 237 238 239 240 241 242 243 244 245 246 247 248 249 250 251 252 253 254 255 256 257 258 259 260 261 262 263 264 265 266 267 268 269 270 271 272 273 274\"}";
    //int pkt_send_err = 0;
    unsigned long int pkt_sent = 0;
    int batch_sent = 0;
    struct rte_mbuf *pkts[BURST_SIZE];
    int batch_size = 0;
    uint16_t nb_tx = 0; // количество успешно переданных пакетов в кольцо TX
    int i=0;

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // ---- Отправка пакета
    while (pkt_sent < TOTAL_MSG_FOR_SEND){
        batch_size = TOTAL_MSG_FOR_SEND - pkt_sent < BURST_SIZE ?
                         TOTAL_MSG_FOR_SEND - pkt_sent :  BURST_SIZE;
        //printf("pkt_sent=%lu, batch_size=%d, i=%d\n", pkt_sent, batch_size, i);
        i = 0;
        // ---- выделяем память и заполняем пакет
        while(i < batch_size){
            // Выделяем mbuf для пакета, память выделяем из ранее созданного пула
            pkts[i] = rte_pktmbuf_alloc(mbuf_pool);
            if (pkts[i] == NULL){ // если не можем выделить, то пул заполнен
                //rte_delay_ms(1);
                continue; // переходим к отправке
            }
            fill_packet(pkts[i], PORT_ID, payload); // заполняем пакет
            i++;
        }
        batch_sent = 0;
        // ---- посылаем либо всю пачку, либо то что смогли, так как кольцо забито
        while (batch_sent < i){
            nb_tx = rte_eth_tx_burst(PORT_ID, 0, pkts, i);
            //if (nb_tx < i)
            //    printf("nb_tx=%d\n", nb_tx);
            batch_sent += nb_tx;
            if (batch_sent < i){
                rte_delay_ms(1); // небольшая задержка, на производительность не влияет на практике
                continue;
            }
        }
        pkt_sent +=  batch_sent;

        //if(pkt_sent % 10000 < BURST_SIZE)
        //    mempool_stat(mbuf_pool);
    }
    printf("pkt_sent=%lu, batch_size=%d, i=%d\n", pkt_sent, batch_size, i);

    clock_gettime(CLOCK_MONOTONIC, &end);
    double sec = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec)/1e9;
    printf("Всего отправклено pkt_sent %lu, Скорость: %.0f pps за sec: %fd \n",
           pkt_sent, pkt_sent / sec, sec);

    rte_delay_ms(100); // даём время на отправку

    // === Диагностика: статистика порта ===
    rte_eth_stats_get(PORT_ID, &stats);
    printf("Статистика порта %u:\n", PORT_ID);
    printf("+++ Отправлено пакетов: %lu из %u\n", stats.opackets, TOTAL_MSG_FOR_SEND);
    printf("+++ Отправлено байт:    %lu\n", stats.obytes);
    printf("+++ Ошибок отправки:    %lu\n", stats.oerrors);

    print_link_status(PORT_ID);

    // Остановка порта и очистка
    rte_eth_dev_stop(PORT_ID);
    rte_eth_dev_close(PORT_ID);

    rte_eal_cleanup();
    return 0;
}
