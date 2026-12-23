uint64_t timestamp     # time since system start (microseconds)  # A logging message, output with FORTRESS_{WARN,ERR,INFO}
uint8_t severity       # log level (same as in the linux kernel, starting with 0)
uint8_t[127] text    
