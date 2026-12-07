#include <linux/module.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/errno.h>
#include <linux/kernel.h>

static char *name = "World";

module_param(name,charp,0444);

static __init int studentname_init(void)
{
	pr_info("Hello %s, Welcome to Linux Kernel Programming!\n",name);

	return 0;
}

static __exit void studentname_exit(void)
{
	pr_info("Bye:) \n");
}


module_init(studentname_init);
module_exit(studentname_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("PROGRAM TO GREET");
MODULE_AUTHOR("PRERANA_ALEESHA");
