#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/moduleparam.h>
#include <linux/errno.h>

//The three parameters should be passed via insmod
static int count = 5; 		//max count of marks to read
module_param(count,int,0444);

static int passing_marks = 40;		//declared passing marks
module_param(passing_marks,int,0444);

static int marks[5];
module_param_array(marks,int,&count,0444); 	//count tells kernel how many marks were given

static __init int marks_init(void)
{
	int i,counter=0; 	//counter is for tracking passed students

	int total=0,avg,min=marks[0],max=marks[0];
	
	for(i=0;i<count;i++)
	{
		if(marks[i] >= 0 && marks[i] <= 100)
		{
			total += marks[i]; 	//calculating the total works
			if(marks[i] >= passing_marks)
			{
				counter++; 	//counting how many students passed
			}

			 if(min > marks[i])
                	{
                        	min = marks[i]; 	//calculating the min marks
                	}
                	if(max < marks[i])
                	{
                        	max = marks[i]; 	//calculating the max marks
                	}

		}
		else
		{
			pr_info("Invalid marks\n"); 	//rejecting invalid inputs
			return -EINVAL;

		}

	}

	if (counter > 0)
                avg = total / counter; 	//calculating the average
        else
                avg = 0;


	pr_info("Total marks : %d\nAverage : %d\nMin marks :%d\nMax marks :%d\nPassed students :%d\n",total,avg,min,max,counter);
	
	return 0;

}

static __exit void marks_exit(void)
{
	pr_info("See you later\n"); 	//will print on __exit()
}

module_init(marks_init);
module_exit(marks_exit);


MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MARKS OF STUDENTS");
MODULE_AUTHOR("ALEESHA_PRERANA");
