cmake_minimum_required(VERSION 3.16)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(ads1299_transport C)
endif()

set(ADS1299_TRANSPORT_SRCS
    "ads1299_transport.c"
    "uart/ads1299_transport_uart.c"
    "usb/ads1299_transport_usb.c"
    "ble/ads1299_transport_ble.c"
    "wifi/ads1299_transport_wifi.c"
    "ethernet/ads1299_transport_ethernet.c"
)

set(ADS1299_TRANSPORT_INC
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/uart"
    "${CMAKE_CURRENT_LIST_DIR}/usb"
    "${CMAKE_CURRENT_LIST_DIR}/ble"
    "${CMAKE_CURRENT_LIST_DIR}/wifi"
    "${CMAKE_CURRENT_LIST_DIR}/ethernet"
    "${CMAKE_CURRENT_LIST_DIR}/../common/data_packet"
)

if(COMMAND idf_component_register)
    idf_component_register(
        SRCS ${ADS1299_TRANSPORT_SRCS}
        INCLUDE_DIRS "." "uart" "usb" "ble" "wifi" "ethernet" "../common/data_packet"
        REQUIRES data_packet
    )
else()
    add_library(ads1299_transport STATIC ${ADS1299_TRANSPORT_SRCS})
    target_include_directories(ads1299_transport PUBLIC ${ADS1299_TRANSPORT_INC})
endif()
