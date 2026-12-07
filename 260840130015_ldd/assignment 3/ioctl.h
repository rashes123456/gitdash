#ifndef BEGINNER_IOCTL
#define BEGINNER_IOCTL

#include <linux/ioctl.h>
#include <linux/types.h>

#define MAGIC 'B'  //magic number

#define BEGINNER_RESET _IO(MAGIC, 0)  //No arguments

#define BEGINNER_GET_LENGTH _IOR(MAGIC, 1, __u32) //Kernel to user space

#define BEGINNER_SET_LENGTH _IOW(MAGIC, 2, __u32) //User space to kernel space

#define BEGINNER_UPDATE_LENGTH _IOWR(MAGIC, 3, __u32) //User space to kernel space & back to user space

#endif






