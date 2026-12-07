#include<linux/module.h> 	//module entry points and paramaters
#include<linux/fs.h>		//file objects
#include<linux/cdev.h>		//struct cdev,cdev_init(),cdev_add(),cdev_del()
#include<linux/device.h>	//class_create,device_create
#include<linux/err.h>		//IS_ERR,PT_ERR
#include<linux/build_bug.h>	//to find a structure from element. recover device object address
#include<linux/slab.h>		//allocate free memory
#include<linux/uaccess.h>	//copy across the userspace
#include<linux/ioctl.h>

#include "ioctl.h"

#define DEV_NAME "beginner"
#define CLASS_NAME "beginner_class"

#define CAPACITY 64		//max bytes in one session

static bool fail_open; 		//default value is false. if fail open is true, return error

struct demo_device
{
	dev_t number;		//denotes major and minor numbers
	struct cdev cdev;	//character device object	
	struct class *class;	//model class during init
	struct device *device;	//model device during init
	bool fail_open;		//test behaviour OPTIONAL

};

static struct demo_device demo; //demo is here

struct session
{
	struct demo_device *owner;//device associated with per open state
	size_t length;		//valid data length
	u8 data[CAPACITY];	//binary byte. not a NULL terminated string
};

static int my_open(struct inode *inode,struct file *file)
{
	struct session *s;	//when open is called, a session is created
	struct demo_device *dev;	

	static const char initial[] = "Hello from kernel\n";	//when read is called from user space, we should get this as output from kernel

	dev = container_of(inode->i_cdev, struct demo_device, cdev); 	//to get the structure details from a structure member

	if(file->f_flags &(O_APPEND | O_TRUNC))
	{
		return -EINVAL;
	}

	if(dev->fail_open)
	{
		return -ENOMEM; 	//error no memory
	}

	//Allocate zeroed memory for a new session
	s=kzalloc(sizeof(*s),GFP_KERNEL); 	//allocate and zero.	clearing the session
	
	if(!s)
		return -ENOMEM;

	memcpy(s->data, initial, sizeof(initial)-1); 	//copying the string to s->data. s is session.
	s->length = sizeof(initial) - 1; 	//getting string length without '\0'
	s->owner = dev;		//Link session back to device
	file->private_data = s; 	//saving the hello from kernel to private data in file structure
	
	return 0;
}

static int my_release(struct inode *inode,struct file *file)
{
	kfree(file->private_data);
	file->private_data = NULL;
	
	return 0;
}

static ssize_t my_read(struct file *file, char __user *buf, size_t count,loff_t *ppos)
{
	struct session *s = file->private_data;

	size_t pos, available, wanted, copied;

	//error mechanism
	if(!count)
		return 0;
	if(*ppos<0)
		return -EINVAL;
	if(*ppos>s->length)
		return 0;

	pos = (size_t)*ppos;
	available = s->length-pos;

	wanted = min(count,available);	//get the minimum value out of both

	copied = wanted - copy_to_user(buf,s->data+pos,wanted); //C_T_U's RETURN VALUE IS NO. OF BYTES NOT COPIED TO THE USER SPACE

	if(!copied) //if it is true(1)
		return -EFAULT; //nothing is copied
	
	*ppos += copied; //no of data that has been copied

	return copied;

}

static ssize_t my_write(struct file *file,const char __user *buf,size_t count, loff_t *ppos)
{
	struct session *s = file->private_data;

	u8 temporary[CAPACITY]; 	//temporary buffer to store data

	size_t pos,available,wanted,copied;
  
	//error mechanisms
	if(file->f_flags & O_APPEND)
		return -EINVAL;

	if(!count)
                return 0;
        if(*ppos<0)
                return -EINVAL;
        if(*ppos >= CAPACITY)
                return -ENOSPC;

	pos = (size_t) *ppos;
	available = CAPACITY - pos;
	wanted = min(count,available);

	copied = wanted - copy_from_user(temporary,buf,wanted);

	if(!copied)
		return -EFAULT;

	memcpy(s->data+pos,temporary,copied); 	//copy data from buffer to session data

	*ppos += copied; 	//updating offset

	if (*ppos > s->length)
	{
		s->length = *ppos; 	//updating the length if it passed previous
	}
	
	return copied;
}

static loff_t my_seek(struct file *file, loff_t offset, int whence)
{
	struct session *s = file->private_data;
	loff_t max_pos = CAPACITY-1; //because it starts from zero
	loff_t base;
	loff_t new_pos;

	switch(whence)
	{
		case SEEK_SET:    //start at 0 & move by offset
			base = 0;
			break;
			
		case SEEK_CUR:    //start at current position + (offset)
			base = file->f_pos;
			break;

		case SEEK_END:    //start at end position + (offset) here offset is -ve
			base = s->length;
			break;

		default:
			return -EINVAL;
	}

	if(offset < -base || offset > max_pos - base) //if offset is less than s->length - 1 that it is going beyond the space, i.e beyond 0, or beyond max
	{
		return -EINVAL;
	}

	new_pos = base + offset;
	file->f_pos = new_pos;
	return new_pos;


}

static long my_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct session *s = file->private_data;
	__u32 length;

	if(!s)
		return -EINVAL;

	switch(cmd)
	{
		case BEGINNER_GET_LENGTH:
			length =(__u32)READ_ONCE(s->length);     //to get the Length of the buffer 

			if(copy_to_user((__u32 __user*)arg, &length, sizeof(length))) //This operation is for kernel to user 
			{
				return -EFAULT;
			}

			pr_info("length sent to user :%u\n", length);
			break;

		default:
			return -EINVAL;
	}

	return 0;

}



static const struct file_operations demo_operation = { //const because we don't want to change the function address
	.owner = THIS_MODULE,
	.open = my_open,
	.release = my_release,
	.write = my_write,
	.read = my_read,
	.llseek = my_seek,
	.unlocked_ioctl = my_ioctl,
};

static int __init my_init(void)
{
	int ret;

	demo.fail_open = fail_open; 	//initialize callback visible state

	ret=alloc_chrdev_region(&demo.number,0,1,DEV_NAME);

	if(ret<0)
		return ret;

	//Initialise cdev structure and associate it with the drivers File operation structure. It does not register the character device only initiates it.
	
	cdev_init(&demo.cdev,&demo_operation); 	//saves data to inode struct
	demo.cdev.owner = THIS_MODULE;


	//Register the initialised character device with kernel's character device subsystem and associate it with a range of device number
	ret = cdev_add(&demo.cdev,demo.number,1); 	//cdev with the kernel for 1 minor number starting at cdev.number
	
	if(ret<0)
	{
		goto err_numbers; 	//if fail, unregister
	}

	demo.class = class_create(THIS_MODULE,CLASS_NAME);
	
	if(IS_ERR(demo.class))
	{
		ret = PTR_ERR(demo.class);
		goto err_cdev;
	}

	demo.device = device_create(demo.class,NULL,demo.number,&demo,DEV_NAME); 	//both in /dev and /sys directories

	if(IS_ERR(demo.device))
	{
			ret=PTR_ERR(demo.device);
			goto err_class;
	}

	pr_info("beginner: major %u and minor %u\n", MAJOR(demo.number),MINOR(demo.number));

	return 0;

err_class:
	class_destroy(demo.class);
err_cdev:
	cdev_del(&demo.cdev); 	//if class creation fails, cdev should be deleted
err_numbers:
	unregister_chrdev_region(demo.number,1);	//if add is failed, deallocate
	return ret;

}

static void __exit my_exit(void)
{
	device_destroy(demo.class,demo.number); 
	class_destroy(demo.class);
	cdev_del(&demo.cdev);
	unregister_chrdev_region(demo.number,1);

	pr_info("cleanup devices\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Manual cdev registration and sequential file operation implementation");
MODULE_AUTHOR("PRERANA_ALEESHA");

