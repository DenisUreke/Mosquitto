#include <mosquitto.h>
#include <iostream>
#include <string>

int main() {
    std::cout << "Mosquitto Test Program" << std::endl;
    std::cout << "Press Enter to begin testing Mosquitto library..." << std::endl;
    std::cin.get();
    
    std::cout << "Initializing Mosquitto library..." << std::endl;
    int result = mosquitto_lib_init();
    
    if (result == MOSQ_ERR_SUCCESS) {
        std::cout << "Mosquitto library initialized successfully!" << std::endl;
    } else {
        std::cerr << "Failed to initialize Mosquitto library. Error code: " << result << std::endl;
        return 1;
    }
    
    std::cout << "Creating Mosquitto client..." << std::endl;
    mosquitto* client = mosquitto_new("test_client", true, nullptr);
    
    if (client) {
        std::cout << "Mosquitto client created successfully!" << std::endl;
        mosquitto_destroy(client);
    } else {
        std::cerr << "Failed to create Mosquitto client." << std::endl;
        mosquitto_lib_cleanup();
        return 1;
    }
    
    std::cout << "Cleaning up Mosquitto library..." << std::endl;
    mosquitto_lib_cleanup();
    
    std::cout << "Test completed!" << std::endl;
    std::cout << "Press Enter to exit..." << std::endl;
    std::cin.get();
    
    return 0;
}