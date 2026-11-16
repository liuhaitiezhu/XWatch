#ifndef APP_FREERTOS_H
#define APP_FREERTOS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Call after CubeMX peripheral and TouchGFX initialization.
 * Starts the PA6 and TouchGFX tasks. Does not return; errors halt in
 * Error_Handler(). */
void App_FreeRTOS_Start(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_FREERTOS_H */
