#include <mosquitto.h>
#include <iostream>
#include <cstring>
#include <chrono>
#include <thread>
#include <string>
#include <random>

//##############################################-MQTT funktioner-###############################################################

//initiera
bool initialize_mqtt(mosquitto** client, const char* client_id) {
    // initiera lib för mosquito
    mosquitto_lib_init();
    
    // Skapa klient
    *client = mosquitto_new(client_id, true, nullptr);
    if (!*client) {
        std::cerr << "Failed to create client instance" << std::endl;
        mosquitto_lib_cleanup();
        return false;
    }
    
    return true;
}

//kopplar upp på broker
bool connect_to_broker(mosquitto* client, const char* broker_address, int port) {
    std::cout << "Connecting to MQTT broker at " << broker_address << ":" << port << std::endl;
    int connect_result = mosquitto_connect(client, broker_address, port, 60);
    
    if (connect_result != MOSQ_ERR_SUCCESS) {
        std::cerr << "Failed to connect to broker: " << mosquitto_strerror(connect_result) << std::endl;
        return false;
    }
    
    std::cout << "Connected to MQTT broker" << std::endl;
    return true;
}

//Publicerar meddellandet
bool publish_message(mosquitto* client, const char* topic, const char* message) {
    int result = mosquitto_publish(client, nullptr, topic, strlen(message), message, 0, false);
    
    /* 
    MQTT anropas med två saker, ett topic och ett message.
    Topic: Destination -> vilken/vilka functioner som ska ta medellandet
    Message: Är datan som skickas detta kan vara ett object med massa data(json)

    I Denna simulator can text en topic vara
    robot/movement
    robot/sensor
    etc

    Funktioner på "andra sidan" (Cloud) är subscribers som lyssnar efter specifika mönste i topics
    t.ex.
    en som lyssnar efter:
    robot/# <-------------- tar alla medellanden som börjar på robot
    robot/sensor <-------------- tar endast de som är robot/sensor
    osv

    Message kan vara json
    {"direction": "forward", "speed": 1.5}
    */
    
    if (result == MOSQ_ERR_SUCCESS) {
        std::cout << "Publicerat med topic: " << topic << std::endl;
        std::cout << "Message: " << message << std::endl; 
        return true;
    } else {
        std::cerr << "Misslyckades publicera topic " << topic << ": " << mosquitto_strerror(result) << std::endl;
        return false;
    }
}

//Avslutar uppkoppling / rensar
void cleanup_mqtt(mosquitto* client) {
    mosquitto_disconnect(client);
    mosquitto_destroy(client);
    mosquitto_lib_cleanup();
}

//#########################################################################################################

// Låtsasdata =)
std::string generate_movement_data() {
    return "{\"direction\": \"forward\", \"speed\": 1.5}";
}

std::string generate_sensor_data() {
    return "{\"temperature\": 25.5, \"humidity\": 60}";
}

std::string generate_status_data() {
    return "{\"status\": \"active\", \"battery\": 75}";
}

std::string generate_error_data() {
    return "{\"code\": \"E001\", \"message\": \"Test error\"}";
}

// Simuleringsfunktionerr
void run_robot_simulation(mosquitto* client, int iterations, int delay_seconds) {
    // Dessa är topics till brokern, typ nycklar till vilken funktion på andra sidan ska ta sig an jobbet
    const char* topic1 = "robot/movement";
    const char* topic2 = "robot/sensor";
    const char* topic3 = "robot/status";
    const char* error_topic = "robot/error";
    
    // nrd generator
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> error_dist(1, 10); // 10% chans till "fel"
    
    // Simulerad loop
    for (int count = 0; count < iterations; count++) {
        // Skapa och publicera rörelse data
        std::string movement_data = generate_movement_data();
        publish_message(client, topic1, movement_data.c_str());
        
        // Skapa occh publicera data
        std::string sensor_data = generate_sensor_data();
        publish_message(client, topic2, sensor_data.c_str());
        
        // Skapa och publicer status data
        std::string status_data = generate_status_data();
        publish_message(client, topic3, status_data.c_str());
        
        // Genererar fel 10% chans
        if (error_dist(gen) == 1) {
            std::string error_data = generate_error_data();
            publish_message(client, error_topic, error_data.c_str());
        }
        
        // Lite paus mellan medellanden
        std::cout << "--------------------------" << std::endl;
        std::cout << "Väntar " << delay_seconds << " sekunder innan nästa update..." << std::endl;
        std::cout << "--------------------------" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(delay_seconds));
    }
}


int main() {
    std::cout << "Låtsasrobot startar" << std::endl;
    
    // Skapar MQTT
    mosquitto* client = nullptr;
    if (!initialize_mqtt(&client, "simple_robot")) {
        return 1;
    }
    
    // Koppla upp till broker
    const char* broker_address = "localhost"; //namnbyte
    int port = 1883;
    
    if (!connect_to_broker(client, broker_address, port)) {
        cleanup_mqtt(client);
        return 1;
    }
    
    // Lite låtsasdata, detta ska självklart inte vara med senare
    const int ITERATIONS = 20;
    const int DELAY_SECONDS = 3;
    run_robot_simulation(client, ITERATIONS, DELAY_SECONDS);
    
    // Rensa broker, koppla ifrån
    std::cout << "Disconnecting from broker..." << std::endl;
    cleanup_mqtt(client);
    
    std::cout << "Låtsasrobot avslutas" << std::endl;
    return 0;
}