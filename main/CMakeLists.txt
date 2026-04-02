idf_component_register(
    SRCS "../src/main.cpp"
    INCLUDE_DIRS "../include" "../src" "../lib/BMI160Gen"
)

# Build SPIFFS image from data/ directory and flash to "spiffs" partition
spiffs_create_partition_image(spiffs ../data FLASH_IN_PROJECT)
