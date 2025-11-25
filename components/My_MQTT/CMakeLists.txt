idf_component_register(
					SRCS 
					"My_MQTT.c"
					
					${IMAGE_SOURCES}
					"../../components/DHT11/DHT11.c" 
					"../../components/BH1750/BH1750.c" 
					"../../components/AS608/AS608.c" 
#					"../../components/My_BSP/My_BSP.c"
					
                    INCLUDE_DIRS 
                    "include"
                    "."
                    "../../components/My_BSP/include" 
                    "../../components/DHT11/include" 
                    "../../components/BH1750/include" 
                    "../../components/AS608/include" 
                    
                    
                    REQUIRES "mqtt"
                    REQUIRES "json"
                    REQUIRES "lwip"
                    REQUIRES "driver"
                    
                    )
