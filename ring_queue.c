#include "ring_queue.h"

/*
*********************************************************************************************************
*
*
*										ring_queue
*                                        环形队列结构
*
* File : ring_queue.c
* By   : Wu Yusheng(http://blog.csdn.net/wuyusheng314)
* Date : 2017/12/5
* version: V1.1
* NOTE(s):
*		2018/01/24  add linux pthread_mutex
* History : 2017/12/5   the original version of RingQueueStruct.
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                     INCLUDES
*********************************************************************************************************
*/
#include "ring_queue.h"

/*
*********************************************************************************************************
*                                   CONSTANTS  常量
*********************************************************************************************************
*/

/*
*********************************************************************************************************
*                                LOCAL FUNCTION DECLARE
*********************************************************************************************************
*/
// 内部使用，给定将给定指针在环形缓冲区内向前移动一步(到尾了会移回头)
inline static void forward_pointer(ring_queue_point p_queue, queue_type_point* p_pointer);

/*
*********************************************************************************************************
*                                        ring_queue_init()
*
* Description : To initialize the ring queue.    初始化环形队列
*
* Arguments   : p_queue   pointer to the ring queue control block;     指向环形队列控制块的指针
*               p_buf     pointer to the buffer(an array);             指向自定义的缓冲区(实际就是个数组)
*               buf_size  the Size of the buffer;                      缓冲区的大小;
*
* Return      : the pointer to the ring queue control block;        返回指向环形队列控制块的指针
*               RQ_ERR_NONE if none error;                                  如果出错了则返回NULL
*
*Note(s):
*********************************************************************************************************
*/

int ring_queue_init(ring_queue_point p_queue, queue_type_point p_buf, int buf_size) {
	if (p_queue == 0x00 || p_buf == 0x00) {
		return RQ_ERR_POINTER_NULL;
	}
	if (buf_size == 0) {
		return RQ_ERR_SIZE_ZERO;
	}
	p_queue->queue_buf_length = 0;
	p_queue->queue_buf = p_buf;
	p_queue->queue_buf_in_point = p_buf;
	p_queue->queue_buf_out_point = p_buf;
	p_queue->queue_buf_max_size = buf_size;
	p_queue->queue_buf_end = p_buf + buf_size;
#ifdef LINUX_SYSTEM
	pthread_mutex_init(&p_queue->m_mux,PTHREAD_PROCESS_PRIVATE);//PTHREAD_PROCESS_PRIVATE。该值表示可以在进程内使用经过初始化的互斥锁。
#endif
	return RQ_ERR_NONE;
}

/*
*********************************************************************************************************
*                                        ring_queue_deinit()
*
* Description : To initialize the ring queue.    退出环形队列
*
* Arguments   : p_queue   pointer to the ring queue control block;     指向环形队列控制块的指针
*
* Return      : the pointer to the ring queue control block;        返回指向环形队列控制块的指针
*               RQ_ERR_NONE if none error;                                  如果出错了则返回NULL
*
*Note(s):
*********************************************************************************************************
*/

int ring_queue_deinit(ring_queue_point p_queue) {
	if (p_queue == 0x00) {
		return RQ_ERR_POINTER_NULL;
	}
	p_queue->queue_buf_length = 0;
	p_queue->queue_buf = 0;
	p_queue->queue_buf_in_point = 0;
	p_queue->queue_buf_out_point = 0;
	p_queue->queue_buf_max_size = 0;
	p_queue->queue_buf_end =0;
	p_queue = 0;
#ifdef LINUX_SYSTEM
	pthread_mutex_destroy(&p_queue->m_mux);
#endif
	return RQ_ERR_NONE;
}
/*
*********************************************************************************************************
*                                        ring_queue_in()
*
* Description : Enqueue an element.    入队一个元素
*
* Arguments   : p_queue   pointer to the ring queue control block;    指向环形队列控制块的指针
*               data     the data to enqueue;                        要入队的数据
*				size	要入队的数据个数
*               option   option when queue is full ,you can choose:  当队列满的时候的选项,你可以选择:
*                            RQ_OPTION_WHEN_FULL_DISCARD_FIRST          抛弃队头的元素来填进去新的元素
*                            RQ_OPTION_WHEN_FULL_DONT_IN                不入队新给的元素

* Return       : the Elements Count after enqueue the element
*                    调用函数后队列中的元素个数
*Note(s)       :
*********************************************************************************************************
*/
int ring_queue_in(ring_queue_point p_queue, queue_type_point p_data, int size, unsigned char option) 
{
	int i = 0;
	unsigned char perr = 0;
	if (p_queue == 0x00) {
		return RQ_ERR_POINTER_NULL;
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	for (i = 0; i < size; i++)
	{
		*p_queue->queue_buf_in_point = *p_data++;                                /* Put character into buffer                */
		if (p_queue->queue_buf_length >= p_queue->queue_buf_max_size) {
			perr = RQ_ERR_BUFFER_FULL;
			if (option == RQ_OPTION_WHEN_FULL_DISCARD_FIRST) {
				forward_pointer(p_queue, &p_queue->queue_buf_out_point); /* Wrap OUT pointer                          */
			}
			else {                                                  // option == RQ_OPTION_WHEN_FULL_DONT_IN
				break;
			}
		}
		else {
			p_queue->queue_buf_length++;                                           /* No, increment character count            */
			perr = RQ_ERR_NONE;
		}
		forward_pointer(p_queue, &p_queue->queue_buf_in_point);   /* Wrap IN pointer                          */
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return perr;
}

/*
*********************************************************************************************************
*                                        ring_queue_get_length()
*
* Description : Get Enqueue element Count.   获取队列中入队元素个数
*
* Arguments   : p_queue   pointer to the ring queue control block;    指向环形队列控制块的指针
*
* Return       : the Elements Count after enqueue the element
*                    调用函数后队列中的元素个数
*Note(s)       :
*********************************************************************************************************
*/
int ring_queue_get_length(ring_queue_point p_queue)
{
#ifdef LINUX_SYSTEM
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	unsigned int rlen = 0;
	if (p_queue == 0x00) {
#ifdef LINUX_SYSTEM
		pthread_mutex_unlock(&p_queue->m_mux);
#endif
		return RQ_ERR_POINTER_NULL;
	}	
	rlen = p_queue->queue_buf_length;
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return rlen;
}

/*
*********************************************************************************************************
*                                        ring_queue_out()
*
* Description : Dequeue an element.       出队一个元素
*
* Arguments   : p_queue   pointer to the ring queue control block;     指向环形队列控制块的指针
*				p_data	data point	读取数据的指针
*				max_size	最多读取的数据个数

* Return      : the last read count;
*Note(s):
*********************************************************************************************************
*/
int ring_queue_out(ring_queue_point p_queue, queue_type_point p_data,int max_size) 
{
	int i = 0;
	if (p_queue == 0x00) {
		return RQ_ERR_POINTER_NULL;
	}
	if (p_queue->queue_buf_length == 0) {
		return RQ_ERR_BUFFER_EMPTY;
	}
	if (p_queue->queue_buf_length < max_size) {
		return RQ_ERR_BUFFER_NOT_ENOUGH;
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	for (i = 0; i < max_size; i++)
	{
		p_queue->queue_buf_length--;                                      /*  decrement character count           */
		*p_data++ = *p_queue->queue_buf_out_point;                      /* Get character from buffer                */
		forward_pointer(p_queue, &p_queue->queue_buf_out_point);        /* Wrap OUT pointer                          */
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return i;
}
/*
*********************************************************************************************************
*                                        ring_queue_look()
*
* Description : Look the given buffer in ring_queue          查看环形队列中指定大小的数据内容，不修改增删队列
*
* Arguments   : p_queue   pointer to the ring queue control block;     指向环形队列控制块的指针
*               p_buf     pointer to the buffer need to look; 查看到的数据所存放的缓存区
*               len      the length of the buffer 缓存区大小（即需要查看的数据数量）
*               perr     a pointer to a variable containing an error message which will be set by this
*                          function to either:
*
* Return      : 实际查看到的数据大小
*
*Note(s):
*********************************************************************************************************
*/

int ring_queue_look(ring_queue_point p_queue, queue_type_point p_data, int max_size)
{
	queue_type_point p_look;
	int look_length = 0;
	int i = 0;
	p_look = p_queue->queue_buf_out_point;
	look_length = p_queue->queue_buf_length;
	if (p_queue == 0x00) {
		return RQ_ERR_POINTER_NULL;
	}
	if (look_length == 0) {
		return RQ_ERR_BUFFER_EMPTY;
	}
	if (look_length < max_size) {
		return RQ_ERR_BUFFER_NOT_ENOUGH;
	}
#ifdef LINUX_SYSTEM
	//printf("look size:=%d\r\n",max_size);
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	for (i = 0; i < max_size; i++)
	{
		look_length--;                                      /*  decrement character count           */
		*p_data++ = *p_look;                      /* Get character from buffer                */
		forward_pointer(p_queue, &p_look);        /* Wrap OUT pointer                          */
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return i;
}
/*
*********************************************************************************************************
*                                        ring_queue_match()
*
* Description : Match the given buffer in ring_queue          在环形队列中匹配给定缓冲区
*
* Arguments   : p_queue   pointer to the ring queue control block;     指向环形队列控制块的指针
*               p_buf     pointer to the chars need to match;
*               len      the length of the chars
* Return      :  -1       Don't match            -1    则没有匹配到
*                >= 0     match                  >= 0  则匹配到了
*
*Note(s):
*********************************************************************************************************
*/

int ring_queue_match(ring_queue_point p_queue, queue_type_point p_buf, int len) {
	queue_type_point p_pos_q, p_cur_q, p_cur_b, p_end_b;
	int queue_len, pos;
	if (p_queue == 0x00) 
		return RQ_ERR_POINTER_NULL;
	if (len > p_queue->queue_buf_length)
		return RQ_ERR_POS;
#ifdef LINUX_SYSTEM
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	p_pos_q = p_queue->queue_buf_out_point;
	p_end_b = p_buf + len;
	pos = 0;
	queue_len = p_queue->queue_buf_length;
	while (queue_len-- >= len) {                                    // if remian length of queue bigger than buffer. continue
		p_cur_q = p_pos_q;
		p_cur_b = p_buf;
		while (p_cur_b != p_end_b && *p_cur_q == *p_cur_b) {    // compare one by one,until match all(p_cur_b==p_end_b) or some one don't match
			forward_pointer(p_queue, &p_cur_q);
			p_cur_b++;
		}
		if (p_cur_b == p_end_b)                                                 // if match all
		{
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
			return pos;
		}
		pos++;
		forward_pointer(p_queue, &p_pos_q);
	}
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return RQ_ERR_POS;
}

/*
*********************************************************************************************************
*                                        ring_queue_clear()
*
* Description:  Clear the ring_queue.        清空环形队列
*
* Arguments  :  p_queue    pointer to the ring queue control block;     指向环形队列控制块的指针
*
* Return:
*
* Note(s):
*********************************************************************************************************
*/

int ring_queue_clear(ring_queue_point p_queue) {
#ifdef LINUX_SYSTEM
	pthread_mutex_lock(&p_queue->m_mux);
#endif
	if (p_queue == 0x00)
		return RQ_ERR_POINTER_NULL;
	p_queue->queue_buf_length = 0;
	p_queue->queue_buf_in_point = p_queue->queue_buf_out_point;
#ifdef LINUX_SYSTEM
	pthread_mutex_unlock(&p_queue->m_mux);
#endif
	return RQ_ERR_NONE;
}

/*
*********************************************************************************************************
*                                       LOCAL FUNCTION
*********************************************************************************************************
*/

inline static void forward_pointer(ring_queue_point p_queue, queue_type_point* p_pointer) 
{
	if (++*p_pointer == p_queue->queue_buf_end)
		*p_pointer = p_queue->queue_buf;        /* Wrap OUT pointer                          */
}
