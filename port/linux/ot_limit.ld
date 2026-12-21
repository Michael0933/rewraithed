/* Ordering-table links are 24-bit (port/include/port/memory_map.h). */
ASSERT(_end <= 0x01000000, "static data crosses the 24-bit ordering-table limit")
