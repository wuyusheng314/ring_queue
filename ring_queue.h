#pragma once
/*
*********************************************************************************************************
*
*
*											ring_queue
*                                         环形队列结构
*
* File : ring_queue.h
* By   : Wu Yusheng(http://blog.csdn.net/wuyusheng314)
* Date : 2017/12/5
* version: V1.0
* NOTE(s): 这段程序用来对一个给定的缓冲区进行模拟环形队列的管理
*                   程序本身不会自动分配缓冲区空间,用户需要自己负责分配空间,并且要保证不直接访问缓存区
*                   // 在某处分配内存空间
*                   queue_type buffer[BUFFER_SIZE];
*                   ring_queue que,*ptr_que;
*                   unsigned char err;
*                   // 初始化
*                   ptr_que = ring_queue_init(&que,buffer,BUFFER_SIZE,&err);
*                   if(err == RQ_ERR_NONE  ){
*                     // 初始化成功,使用其他函数
*                   }
* History : 2017/12/5   the original version of RingQueueStruct.
*********************************************************************************************************
*/


#ifndef   RING_QUEUE_H
#define   RING_QUEUE_H

/*
*********************************************************************************************************
*                                       INCLUDES
*********************************************************************************************************
*/
//#define MCU				1	//when mcu no os	
#define LINUX_SYSTEM 		1	//when system is linux
//#define WINDOWS_SYSTEM		1	// when system is windows
#ifdef LINUX_SYSTEM
#include <pthread.h>
#endif
#ifdef __cplusplus
extern "C"
{

#endif
/*
*********************************************************************************************************
*                                        CONSTANTS     常量
*********************************************************************************************************
*/
#define   RQ_ERR_NONE                        (0)
#define   RQ_ERR_POINTER_NULL                (-1)
#define   RQ_ERR_SIZE_ZERO                   (-2)
#define   RQ_ERR_BUFFER_FULL                 (-3)
#define   RQ_ERR_BUFFER_EMPTY                (-4)
#define   RQ_ERR_BUFFER_NOT_ENOUGH			 (-5)
#define   RQ_ERR_POS						 (-6)

#define   RQ_OPTION_WHEN_FULL_DISCARD_FIRST  (0)       // discard the first element when ring buffer is full
#define   RQ_OPTION_WHEN_FULL_DONT_IN        (1)       // discard new element when ring buffer is full



/*
*********************************************************************************************************
*                                    DATA TYPE    数据类型
*********************************************************************************************************
*/

// define the data type that stores in the ring_queue.       定义存在环形缓冲区内的数据的类型
typedef volatile unsigned char queue_type;
typedef queue_type* queue_type_point;
typedef struct {
	volatile int  queue_buf_length;              /* Length of characters in the ring buffer */
	int  queue_buf_max_size;             /* Ring buffer Max Size */
	queue_type_point queue_buf_in_point;                    /* Pointer to where next character will be inserted        */
	queue_type_point queue_buf_out_point;                   /* Pointer from where next character will be extracted     */
	queue_type_point queue_buf;                         /* Ring buffer array */
	queue_type_point queue_buf_end;                      /* Point to the end of the buffer */
#ifdef LINUX_SYSTEM
	pthread_mutex_t  m_mux;
#endif
} ring_queue,*ring_queue_point;

/*
*********************************************************************************************************
*                                  FUNCTION PROTOTYPES 函数原型
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                        ring_queue_init()
*
* Description :  open ring_queue.   环形队列初始化
*
* Arguments   :  p_queue  pointer to the ring queue control block;     指向环形队列控制块的指针
*
* Return      :  init result
* Note(s)     :
*********************************************************************************************************
*/
int ring_queue_init(ring_queue_point p_queue, queue_type_point p_buf, int buf_size);
int ring_queue_deinit(ring_queue_point p_queue);
int ring_queue_in(ring_queue_point p_queue, queue_type_point p_data, int size, unsigned char option);
int ring_queue_get_length(ring_queue_point p_queue);
int ring_queue_look(ring_queue_point p_queue, queue_type_point p_data, int max_size);
int ring_queue_out(ring_queue_point p_queue, queue_type_point p_data, int max_size);
int ring_queue_match(ring_queue_point p_queue, queue_type_point p_buf, int len);
int ring_queue_clear(ring_queue_point p_queue);
#ifdef __cplusplus
}; //end of extern "C" {
#endif
#endif

