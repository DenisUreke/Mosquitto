#include <mosquitto.h>
#include <iostream>
#include <cstring>
#include <chrono>
#include <thread>
#include <string>
#include <random>

using namespace std;

// ##############################################-MQTT funktioner-###############################################################

// initiera
bool initialize_mqtt(mosquitto **client, const char *client_id)
{
    // initiera lib för mosquito
    mosquitto_lib_init();

    // Skapa klient
    *client = mosquitto_new(client_id, true, nullptr);
    if (!*client)
    {
        cerr << "Failed to create client instance" << endl;
        mosquitto_lib_cleanup();
        return false;
    }

    return true;
}

// kopplar upp på broker
bool connect_to_broker(mosquitto *client, const char *broker_address, int port)
{
    cout << "Connecting to MQTT broker at " << broker_address << ":" << port << endl;
    int connect_result = mosquitto_connect(client, broker_address, port, 60);

    if (connect_result != MOSQ_ERR_SUCCESS)
    {
        cerr << "Failed to connect to broker: " << mosquitto_strerror(connect_result) << endl;
        return false;
    }

    cout << "Connected to MQTT broker" << endl;

    // Försöker reconnecta till broker efter 2 sekunder, sedan 4, 6, 8, 10, sedan var 10:e sekund (så det inte överbelastas med anrop)
    mosquitto_reconnect_delay_set(client, 2, 10, true);

    return true;
}

// Publicerar meddellandet
bool publish_message(mosquitto *client, const char *topic, const char *message)
{
    int result = mosquitto_publish(client, nullptr, topic, strlen(message), message, 0, false); // Deta är anropet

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

    if (result == MOSQ_ERR_SUCCESS)
    {
        cout << "Publicerat med topic: " << topic << endl;
        cout << "Message: " << message << endl;
        return true;
    }
    else
    {
        cerr << "Misslyckades publicera topic " << topic << ": " << mosquitto_strerror(result) << endl;
        return false;
    }
}

// Avslutar uppkoppling / stoppar återkopplingsloop osv.
void cleanup_mqtt(mosquitto *client)
{
    mosquitto_loop_stop(client, true);
    mosquitto_disconnect(client);
    mosquitto_destroy(client);
    mosquitto_lib_cleanup();
}

// #########################################################################################################

// Låtsasdata =)
string generate_movement_data()
{
    return "{\"direction\": \"forward\", \"speed\": 1.5}";
}

string generate_sensor_data()
{
    return "{\"temperature\": 25.5, \"humidity\": 60}";
}

string generate_status_data()
{
    return "{\"status\": \"active\", \"battery\": 75}";
}

string generate_error_data()
{
    return "{\"code\": \"E001\", \"message\": \"Test error\"}";
}

string generate_robot_event(const string &action, const string &url, const string &identification)
{
    return "{"
           "\"action\": \"" +
           action + "\", "
                    "\"imageUrl\": \"" +
           url + "\", "
                 "\"identification\": \"" +
           identification + "\""
                            "}";
}

// Simuleringsfunktionerr
void run_robot_simulation(mosquitto *client, int iterations, int delay_seconds)
{
    // Dessa är topics till brokern, typ nycklar till vilken funktion på andra sidan ska ta sig an jobbet
    const char *topic1 = "robot/movement";
    const char *topic2 = "robot/sensor";
    const char *topic3 = "robot/status";
    const char *error_topic = "robot/error";

    // nrd generator
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> error_dist(1, 10); // 10% chans till "fel"

    // Simulerad loop
    for (int count = 0; count < iterations; count++)
    {
        // Skapa och publicera rörelse data
        string movement_data = generate_movement_data();
        publish_message(client, topic1, movement_data.c_str());

        // Skapa occh publicera data
        string sensor_data = generate_sensor_data();
        publish_message(client, topic2, sensor_data.c_str());

        // Skapa och publicer status data
        string status_data = generate_status_data();
        publish_message(client, topic3, status_data.c_str());

        // Genererar fel 10% chans
        if (error_dist(gen) == 1)
        {
            string error_data = generate_error_data();
            publish_message(client, error_topic, error_data.c_str());
        }

        // Lite paus mellan medellanden
        cout << "--------------------------" << endl;
        cout << "Väntar " << delay_seconds << " sekunder innan nästa update..." << endl;
        cout << "--------------------------" << endl;
        this_thread::sleep_for(chrono::seconds(delay_seconds));
    }
}

void send_test_robot_events(mosquitto *client)
{
    const char *topic = "robot/event";

    string gnome_json = generate_robot_event(
        "Stopped for garden figure",
        "https://m.media-amazon.com/images/I/81PFXTGFDFL._AC_SL1500_.jpg",
        "drunk garden gnome");

    string dog_json = generate_robot_event(
        "Stopped for something strange",
        "https://img.freepik.com/premium-photo/funny-dog-laying-upside-down-grass-field-showing-his-teeth_261737-1212.jpg?w=826",
        "weird-looking dog");

    publish_message(client, topic, gnome_json.c_str());
    this_thread::sleep_for(chrono::seconds(5));

    publish_message(client, topic, dog_json.c_str());
}

// ################################################################################### SUBSCRIBER
// #### Detta har ingenting med själva publisher och göra utan är data som kommer IN till roboten utifrån genom MQTT ####//
void system_check(struct mosquitto *client, void *userdata, const struct mosquitto_message *message)
{
    string topic(message->topic);

    if (topic == "system/check/robot")
    {
        cout << "Robot pinged!: [System Check] Robot is up" << endl;

        const char *reply_topic = "system/status/robot";
        const char *reply_msg = "Robot is alive";

        int result = mosquitto_publish(client, nullptr, reply_topic, strlen(reply_msg), reply_msg, 0, false);
        if (result == MOSQ_ERR_SUCCESS)
        {
            cout << "[Robot] Published system/status/robot successfully ✅" << endl;
        }
        else
        {
            cerr << "[Robot] Failed to publish status: " << mosquitto_strerror(result) << endl;
        }
    }
    else
    {
        cout << "[Robot] Received system check, but topic was: " << topic << endl;
    }
}

void on_message(struct mosquitto *client, void *userdata, const struct mosquitto_message *message)
{
    string topic(message->topic);

    if (message->payloadlen)
    {
        string payload(static_cast<char *>(message->payload), message->payloadlen);
        cout << "\n[Robot] Fick meddelande med topic [" << topic << "]: " << payload << endl;
    }
    else
    {
        cout << "\n[Robot] Tomt meddelande med topic [" << topic << "]" << endl;
    }

    // Always check for system check regardless of payload
    if (topic.rfind("system/check/", 0) == 0)
    {
        system_check(client, userdata, message);
    }

    // Handle consolidated telemetry request
    if (topic == "robot/telemetry/get" && message->payloadlen == 0)
    {
        cout << "\n[Robot] Received consolidated telemetry request" << endl;

        // ========================================================================================
        // REAL IMPLEMENTATION
        /*
        // Battery information
        tIBattery_Level batteryLevel;
        Battery.GetBatteryLevel(batteryLevel);

        bool isCharging;
        Battery.IsCharging(isCharging);

        tDuration remainingChargingTime;
        Battery.GetRemainingChargingTime(remainingChargingTime);

        // Driver information
        tSpeed speed;
        Driver.GetSpeed(speed);

        tSpeed targetSpeed;
        Driver.GetTargetSpeed(targetSpeed);

        bool isDrivingForward;
        Driver.IsDrivingForward(isDrivingForward);

        tIDriver_Acc acceleration;
        Driver.GetAcceleration(acceleration);

        tAngle steering;
        Driver.GetSteeringAngle(steering);

        // Collision information
        bool collisionFront, collisionRear;
        Collision.GetSensorStatus(collisionFront, collisionRear);

        // Settings
        tIBattery_Level batteryGoHome;
        DrivingSettings.GetBatteryLevelGoingHome(batteryGoHome);

        // Error information
        tIMessages_MessageCode errorCode;
        MowerApp.GetError(errorCode);

        // Create JSON object with all the collected data
        nlohmann::json telemetryData;
        telemetryData["battery"]["level"] = batteryLevel;
        telemetryData["battery"]["isCharging"] = isCharging;
        telemetryData["battery"]["remainingTime"] = remainingChargingTime;

        telemetryData["driver"]["speed"] = speed;
        telemetryData["driver"]["targetSpeed"] = targetSpeed;
        telemetryData["driver"]["isDrivingForward"] = isDrivingForward;
        telemetryData["driver"]["acceleration"] = acceleration;
        telemetryData["driver"]["steering"] = steering;

        telemetryData["collision"]["front"] = collisionFront;
        telemetryData["collision"]["rear"] = collisionRear;

        telemetryData["settings"]["batteryGoHome"] = batteryGoHome;

        telemetryData["error"]["code"] = errorCode;

        // Convert JSON to string
        string jsonString = telemetryData.dump();
        */
        // ========================================================================================

        // Mock data
        string jsonString = R"({
            "battery": {
                "level": 84,
                "isCharging": true,
                "remainingTime": 600
            },
            "driver": {
                "speed": 1.5,
                "targetSpeed": 2.0,
                "isDrivingForward": true,
                "acceleration": 0.8,
                "steering": 0.3
            },
            "collision": {
                "front": false,
                "rear": true
            },
            "settings": {
                "batteryGoHome": 30
            },
            "error": {
                "code": "E001"
            }
        })";

        const char *reply_topic = "robot/telemetry/to/dashboard";
        mosquitto_publish(client, nullptr, reply_topic, jsonString.length(), jsonString.c_str(), 0, false);
        cout << "[Robot] Published consolidated telemetry data to " << reply_topic << endl;
    }
}

// ###################################################################################
//  #### Function to check for errors #####
void start_error_checking(struct mosquitto *client)
{
    // Start a thread that checks for errors every 3 seconds
    thread error_thread([client]()
                        {
        while(true) {
            cout << "IN LOOOP" << endl;
            // REAL IMPLEMENTATION (COMMENTED OUT)
            /*
            // Get the current error from the mower
            tIMessages_MessageCode errorCode;
            MowerApp.GetError(errorCode);
            
            // Check if there's an actual error (not MSG_ID_NO_MESSAGE which is 0)
            if (errorCode != 0) {
                // Get additional information about the error if needed
                bool isConfirmable;
                MowerApp.IsErrorConfirmable(isConfirmable);
                
                // Create JSON object with error information
                nlohmann::json errorData;
                errorData["code"] = errorCode;
                errorData["confirmable"] = isConfirmable;
                
                // Optional: Get the error message text based on the code
                // This would require you to implement a mapping from error codes to messages
                errorData["message"] = getErrorMessage(errorCode);
                
                // Convert to string and publish
                string jsonString = errorData.dump();
                mosquitto_publish(client, nullptr, "robot/error", jsonString.length(), jsonString.c_str(), 0, false);
                
                cout << "[Robot] Published error: " << errorCode << endl;
            }
            */
            
            // For testing: Randomly generate an error about 10% of the time
            random_device rd;
            mt19937 gen(rd());
            uniform_int_distribution<int> errorProb(1, 2);
            
            if (errorProb(gen) == 1) { 
                // Mock error data
                string jsonString = R"({
                    "code": "E001",
                    "message": "Test error condition",
                    "confirmable": true
                })";
                
                mosquitto_publish(client, nullptr, "robot/error", jsonString.length(), jsonString.c_str(), 0, false);
                cout << "[Robot] Published mock error" << endl;
            }
            
            // Sleep for 3 seconds
            this_thread::sleep_for(chrono::seconds(3));
        } });

    // Detach the thread so it runs independently
    error_thread.detach();
    cout << "[Robot] Started error checking thread" << endl;
}
// #### Detta har ingenting med själva publisher och göra utan är data som kommer IN till roboten utifrån genom MQTT ####//
// ################################################################################### SUBSCRIBER

int main()
{
    cout << "Låtsasrobot startar" << endl;

    // Skapar MQTT
    mosquitto *client = nullptr;
    if (!initialize_mqtt(&client, "simple_robot"))
    {
        return 1;
    }

    // Set credentials
    const char *mqtt_user = "robot";
    const char *mqtt_password = "robot123";
    if (mosquitto_username_pw_set(client, mqtt_user, mqtt_password) != MOSQ_ERR_SUCCESS)
    {
        std::cerr << "Failed to set MQTT username and password." << std::endl;
        cleanup_mqtt(client);
        return 1;
    }

    // Connect to broker
    const char *broker_address = "192.168.0.31";
    int port = 1883;

    if (!connect_to_broker(client, broker_address, port))
    {
        cleanup_mqtt(client);
        return 1;
    }

    // ################################################################################### SUBSCRIBER
    //  Detta är endast till litsener för att visa exempel på hur man lyssnar på brokern
    //  alltså man kopplar upp på exakt samma sätt men använder detta för att lyssna på medellanden som går genom brokern

    // callback när ett meddellande kommer in vilken funktion som ska kallas
    mosquitto_message_callback_set(client, on_message);

    // Vilken topic vi vill lyssna på
    mosquitto_subscribe(client, nullptr, "robot/#", 0);
    mosquitto_subscribe(client, nullptr, "robot/test", 0);
    mosquitto_subscribe(client, nullptr, "system/check/#", 0);
    // ################################################################################### SUBSCRIBER

    // loop som kollar om man är uppkopplad
    mosquitto_loop_start(client);

    // Start the error checking in its own thread
    thread error_check_thread(start_error_checking, client);

    // Lite låtsasdata, detta ska självklart inte vara med senare
    const int ITERATIONS = 20;
    const int DELAY_SECONDS = 2;
    run_robot_simulation(client, ITERATIONS, DELAY_SECONDS);
    send_test_robot_events(client);

    // Rensa broker, koppla ifrån
    cout << "Disconnecting from broker..." << endl;
    cleanup_mqtt(client);

    cout << "Låtsasrobot avslutas" << endl;
    return 0;
}