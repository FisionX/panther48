# MyGPIO gpio control component

- `mygpio_set_direction(pin, mode)` selects the GPIO function and configures push-pull output or input with an internal pull-up.
- `mygpio_digital_write(pin, state)` sets an output high or low. `mygpio_get_level(pin, &state)` reads the input level.
- `mygpio_set_intr(pin, type, callback, ctx)` configures a pulled-up input for rising, falling, or either edge. The handler clears the pending bit before calling `callback(ctx)` in interrupt context; keep callbacks short and use ISR-safe APIs. Each pin can be registered only once.

```c
#include "mygpio.h"

ESP_ERROR_CHECK(mygpio_set_direction(2, MYGPIO_MODE_OUTPUT));
ESP_ERROR_CHECK(mygpio_digital_write(2, true));

bool level;
ESP_ERROR_CHECK(mygpio_set_direction(3, MYGPIO_MODE_INPUT));
ESP_ERROR_CHECK(mygpio_get_level(3, &level));
```
