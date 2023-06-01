#include <zephyr.h>

#include "csk_os_memory.h"
#include "csk_os_semaphore.h"

typedef struct {
	struct k_sem *sem;
} z_sem_t;

SemaphoreHandle_t csk_os_semaphore_create(uint32_t init_count, uint32_t max_count)
{
	z_sem_t *z_sem = csk_os_malloc(sizeof(z_sem_t));
	if (z_sem == NULL) {
		return NULL;
	}

	z_sem->sem = csk_os_malloc(sizeof(struct k_sem));
	if (z_sem->sem == NULL) {
		goto __cleanup;
	}

	int ret = k_sem_init(z_sem->sem, init_count, max_count);
	if (ret != 0) {
		goto __cleanup;
	}
	return z_sem;

__cleanup:
	if (z_sem->sem) {
		csk_os_free(z_sem->sem);
		z_sem->sem = NULL;
	}
    csk_os_free(z_sem);
    z_sem = NULL;

	return NULL;
}

SemaphoreHandle_t xSemaphoreCreateMutex( void )
{
    SemaphoreHandle_t sem = csk_os_semaphore_create(0, 1);
	xSemaphoreGive(sem);
	return sem;
}

SemaphoreHandle_t xSemaphoreCreateBinary( void )
{
    return csk_os_semaphore_create(0, 1);
}

SemaphoreHandle_t xSemaphoreCreateCounting( UBaseType_t uxMaxCount, UBaseType_t uxInitialCount )
{
    return csk_os_semaphore_create(uxInitialCount, uxMaxCount);
}

void vSemaphoreDelete( SemaphoreHandle_t xSemaphore )
{
	z_sem_t *z_sem = xSemaphore;
	csk_os_free(z_sem->sem);
	z_sem->sem = NULL;
	csk_os_free(z_sem);
	z_sem = NULL;
}

BaseType_t xSemaphoreTake( SemaphoreHandle_t xSemaphore, TickType_t xTicksToWait )
{
	z_sem_t *z_sem = xSemaphore;
    k_timeout_t timeout = Z_TIMEOUT_TICKS(xTicksToWait);
	printk("xSemaphoreTake %p, timeout %d\n", xSemaphore, timeout);
	int ret = k_sem_take(z_sem->sem, timeout);
	printk("xSemaphoreTake ret:%d\n", ret);
	if (ret != 0) {
		return false;
	}
	return true;
}

BaseType_t xSemaphoreGive( SemaphoreHandle_t xSemaphore )
{
	z_sem_t *z_sem = xSemaphore;
	printk("xSemaphoreGive %p\n", xSemaphore);
	k_sem_give(z_sem->sem);
	return true;
}

BaseType_t uxSemaphoreGetCount( SemaphoreHandle_t xSemaphore )
{
	z_sem_t *z_sem = xSemaphore;
	return k_sem_count_get(z_sem->sem);
}