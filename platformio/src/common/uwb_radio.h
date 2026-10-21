#pragma once

// Bring up the DW3000 with the shared radio config and antenna delays.
// Same call sequence as both upstream sketches; halts on failure.
void uwb_radio_init(void);
