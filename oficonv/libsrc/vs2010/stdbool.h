#ifndef DCMTK_VS2010_STDBOOL_H
#define DCMTK_VS2010_STDBOOL_H

#ifdef __cplusplus
#define __bool_true_false_are_defined 1
#else
typedef unsigned char _Bool;
#define bool _Bool
#define true 1
#define false 0
#define __bool_true_false_are_defined 1
#endif

#endif
