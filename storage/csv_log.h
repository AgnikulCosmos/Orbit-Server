#ifndef CSVLOG
#define CSVLOG

#include<stdio.h>
#include<stdint.h>
#include "../core/job_pool.h"

int csv_init_all(void);
void csv_close_all(void);
void csv_writer(packet_job_t *job);




#endif