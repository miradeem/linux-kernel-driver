#ifndef MYDRIVER_H
#define MYDRIVER_H

#include <linux/ioctl.h>

#define MYDRIVER_MAGIC 'k'

/* _IO  = no data transfer */
/* _IOR = kernel → user   */
/* _IOW = user → kernel   */

#define MYDRIVER_CLEAR    _IO(MYDRIVER_MAGIC,   0)
#define MYDRIVER_GET_LEN  _IOR(MYDRIVER_MAGIC,  1, int)
#define MYDRIVER_SET_MODE _IOW(MYDRIVER_MAGIC,  2, int)

#endif