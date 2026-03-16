#!/bin/bash

set -e

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
DEMO_DIR="${SCRIPT_DIR}"
CLIENT_DIR=$(cd "${SCRIPT_DIR}/../data_mining" && pwd)
FRAMEWORK_DIR=$(cd "${SCRIPT_DIR}/../datamgr_service/services/distributeddataservice/framework/include" && pwd)
OUT_DIR="${SCRIPT_DIR}/../datamgr_service/services/distributeddataservice/service/data_mining/config/plugins/libs"

# This helper validates the sibling layout locally:
# - reusable ETL client headers come from ../data_mining
# - generated demo plugin so files are copied under datamgr_service config/plugins/libs
mkdir -p "${OUT_DIR}"

COMMON_INCLUDE=(
  "-I${CLIENT_DIR}/include"
  "-I${DEMO_DIR}"
  "-I${FRAMEWORK_DIR}"
)

build_one() {
  local src_file="$1"
  local out_file="$2"
  g++ -std=c++17 -fPIC -shared "${COMMON_INCLUDE[@]}" "${src_file}" -o "${OUT_DIR}/${out_file}"
}

build_one "${DEMO_DIR}/sources/sms_source.cpp" "libsms_source_plugin.so"
build_one "${DEMO_DIR}/sources/location_source.cpp" "liblocation_source_plugin.so"
build_one "${DEMO_DIR}/sources/calendar_source.cpp" "libcalendar_source_plugin.so"
build_one "${DEMO_DIR}/sources/notification_source.cpp" "libnotification_source_plugin.so"
build_one "${DEMO_DIR}/sources/graph_source.cpp" "libgraph_source_plugin.so"

build_one "${DEMO_DIR}/operators/behavior_parser_operator.cpp" "libbehavior_parser_operator_plugin.so"
build_one "${DEMO_DIR}/operators/travel_entity_extract_operator.cpp" "libtravel_entity_extract_operator_plugin.so"
build_one "${DEMO_DIR}/operators/taxi_notification_extract_operator.cpp" "libtaxi_notification_extract_operator_plugin.so"
build_one "${DEMO_DIR}/operators/context_operator.cpp" "libcontext_operator_plugin.so"
build_one "${DEMO_DIR}/operators/confidence_operator.cpp" "libconfidence_operator_plugin.so"

build_one "${DEMO_DIR}/sinks/graph_sink.cpp" "libgraph_sink_plugin.so"
