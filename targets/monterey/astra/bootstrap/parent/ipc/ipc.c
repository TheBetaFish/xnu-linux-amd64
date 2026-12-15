/* Owned scoped IPC round trip. Original XNU port traps and mach_msg. */
#include <mach/mach.h>
#include <mach/mach_traps.h>
#include <stdint.h>
int ipc_test(void) {
    mach_port_t task=task_self_trap(), port=MACH_PORT_NULL;
    struct { mach_msg_header_t head; uint32_t value; } send={0};
    struct { mach_msg_header_t head; uint32_t value; mach_msg_max_trailer_t trailer; } recv={0};
    if (!task || _kernelrpc_mach_port_allocate_trap(task,MACH_PORT_RIGHT_RECEIVE,&port)!=KERN_SUCCESS || !port) return 1;
    if (_kernelrpc_mach_port_insert_right_trap(task,port,port,MACH_MSG_TYPE_MAKE_SEND)!=KERN_SUCCESS) return 2;
    send.head.msgh_bits=MACH_MSGH_BITS(MACH_MSG_TYPE_COPY_SEND,0);
    send.head.msgh_size=sizeof(send); send.head.msgh_remote_port=port; send.head.msgh_id=361; send.value=0x584e554c;
    if (mach_msg(&send.head,MACH_SEND_MSG|MACH_SEND_TIMEOUT,sizeof(send),0,MACH_PORT_NULL,1000,MACH_PORT_NULL)!=MACH_MSG_SUCCESS) return 3;
    if (mach_msg(&recv.head,MACH_RCV_MSG|MACH_RCV_TIMEOUT,0,sizeof(recv),port,1000,MACH_PORT_NULL)!=MACH_MSG_SUCCESS) return 4;
    if (recv.head.msgh_id!=361 || recv.head.msgh_size!=sizeof(send) || recv.head.msgh_local_port!=port || recv.value!=0x584e554c) return 5;
    if (_kernelrpc_mach_port_deallocate_trap(task,port)!=KERN_SUCCESS) return 6;
    if (_kernelrpc_mach_port_mod_refs_trap(task,port,MACH_PORT_RIGHT_RECEIVE,-1)!=KERN_SUCCESS) return 7;
    return 0;
}
