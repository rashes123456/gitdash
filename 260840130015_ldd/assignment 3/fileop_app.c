#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <stdint.h>

#include "ioctl.h"

#define DEV_NAME "/dev/beginner"

int main()
{
	int fd;

	char writebuff[]= "Hello from user";
	char readbuff[64] = {0};
	int written, text;

	uint32_t length = 0;

	//open operation
	fd = open(DEV_NAME, O_RDWR);

	if(fd < 0)
	{
		perror("error opening file\n");
		return 1;
	}


	//read operation 
        text = read(fd,readbuff,sizeof(readbuff)-1);

        if(text < 0)
        {
                perror("read failed\n");
                close(fd);
                return 1;
        }

        readbuff[text] = '\0';

        printf("Data read: %s\n",readbuff);

//write operation
	written = write(fd,writebuff,strlen(writebuff));

	if(written < 0)
	{
		perror("write failed\n");
		close(fd);
		return 1;
	}

//	printf("Data written: %s\n",writebuff);

	
//Changing offset using lseek
	if(lseek(fd,0,SEEK_SET) < 0)
	{
		perror("lseek failed\n");
		close (fd);
		return 1;
	}

	printf("Pos changed\n");

	//read operation
	text = read(fd,readbuff,sizeof(readbuff)-1);

	if(text < 0)
	{
		perror("read failed\n");
                close(fd);
                return 1;
        }

	readbuff[text] = '\0';

        printf("Data read: %s\n",readbuff);

	//IOCTL
	if(ioctl(fd,BEGINNER_GET_LENGTH,&length) < 0)
	{
		perror("ioctl failed\n");
		close(fd);
		return 1;
	}

	printf("Buffer length: %u\n",length);

	//close
	close(fd);
	printf("Device closed\n");

	return 0;

}





















