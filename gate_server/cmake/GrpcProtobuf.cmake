# Generate protobuf + gRPC sources from proto/message.proto
function(chat_backend_generate_grpc PROTO_FILE OUT_SRCS_VAR)
    get_filename_component(PROTO_ABS "${PROTO_FILE}" ABSOLUTE)
    get_filename_component(PROTO_DIR "${PROTO_ABS}" DIRECTORY)
    get_filename_component(PROTO_NAME "${PROTO_ABS}" NAME_WE)

    set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    file(MAKE_DIRECTORY "${GEN_DIR}")

    set(PB_CC "${GEN_DIR}/${PROTO_NAME}.pb.cc")
    set(PB_H "${GEN_DIR}/${PROTO_NAME}.pb.h")
    set(GRPC_CC "${GEN_DIR}/${PROTO_NAME}.grpc.pb.cc")
    set(GRPC_H "${GEN_DIR}/${PROTO_NAME}.grpc.pb.h")

    find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)

    add_custom_command(
        OUTPUT ${PB_CC} ${PB_H}
        COMMAND ${Protobuf_PROTOC_EXECUTABLE}
        ARGS --cpp_out=${GEN_DIR} -I ${PROTO_DIR} ${PROTO_ABS}
        DEPENDS ${PROTO_ABS}
        COMMENT "Generating ${PROTO_NAME}.pb"
    )

    add_custom_command(
        OUTPUT ${GRPC_CC} ${GRPC_H}
        COMMAND ${Protobuf_PROTOC_EXECUTABLE}
        ARGS --grpc_out=${GEN_DIR}
            --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
            -I ${PROTO_DIR} ${PROTO_ABS}
        DEPENDS ${PROTO_ABS}
        COMMENT "Generating ${PROTO_NAME}.grpc.pb"
    )

    set(${OUT_SRCS_VAR} ${PB_CC} ${GRPC_CC} PARENT_SCOPE)
    set(CHAT_BACKEND_PROTO_GEN_DIR ${GEN_DIR} PARENT_SCOPE)
endfunction()
