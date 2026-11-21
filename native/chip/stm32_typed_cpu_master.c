#include <nuttx/config.h>
#include <nuttx/typed/memory.h>
#include <stm32h7_typed_master.h>

os_result os_typed_current_cpu_master_id(os_master_id *out)
{
  if (out == NULL)
    {
      return (os_result){.code = OS_INVALID_ARGUMENT,
                         .domain = OS_DOMAIN_PLATFORM};
    }

#if defined(CONFIG_SMP) || defined(CONFIG_ARCH_STM32H7_DUALCORE)
  return (os_result){.code = OS_UNSUPPORTED,
                     .domain = OS_DOMAIN_PLATFORM};
#else
  *out = STM32H7_TYPED_CPU_MASTER_ID;
  return (os_result){.code = OS_OK, .domain = OS_DOMAIN_PLATFORM};
#endif
}
