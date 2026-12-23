#include "mqtt_topics.h"
#include "../src/node_gateway/rh_window.h"
#include <assert.h>
#include <string.h>

int main(void) {
    rh_window_t window = {0};
    float rh;
    assert(!rh_take(&window, &rh));
    rh_add(&window, 78.0f);
    rh_add(&window, 82.0f);
    assert(rh_take(&window, &rh) && rh == 78.0f);
    rh_add(&window, 100.0f);
    assert(rh_take(&window, &rh) && rh == 100.0f);
    assert(!rh_take(&window, &rh));
    uint8_t mac[] = {2,0,0,0,0,1};
    char topic[64], uid[18], buf[256];
    FORMAT_MAC(uid, mac);
    MAKE_TELEMETRY_TOPIC(topic, mac);
    assert(strcmp(topic, "swiftlead/tel/02:00:00:00:00:01") == 0);
    assert(mqtt_build_control_json(buf, 4, uid, "sprayer_set", 1, 1) == -1);
    assert(mqtt_build_control_json(buf, sizeof buf, uid, "sprayer_set", 1, 1) > 0);
    assert(strstr(buf, "\"action\":\"sprayer_set\",\"value\":1"));
    assert(mqtt_build_telemetry_json(buf, sizeof buf, uid, 28.5, 75.2, 0.15, -62, 1798060000, 123) > 0);
    puts(buf);
}
