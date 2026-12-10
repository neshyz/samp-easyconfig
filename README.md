# easyConfig

Configuraciones en archivos JSON para Pawn, sin repetir código de carga. Si un campo no existe en el archivo y se pasa un valor por defecto, ese valor se escribe solo: la primera vez que corre el script el archivo queda completo y listo para editar.

Depende de [pawn-json](https://github.com/Southclaws/pawn-json) (plugin `json`).

## Instalación

1. Tener el plugin `json` cargado y su include (`json.inc`).
2. Crear la carpeta `scriptfiles/config/` (el plugin no crea carpetas).
3. Incluir después de `<a_samp>` / `<open.mp>`:

```pawn
#include <a_samp>
#include <json>
#include <easyconfig>
```

## Uso

```pawn
new Config:config = cfg_File("anticheat"); // scriptfiles/config/anticheat.json

cfg_GetFloat(config, "psync_slap_maxdist", g_AC_PSYNC_SLAP_MAXDIST, 50.0);
cfg_GetInt(config, "psync_slap_filter_hoursplayed", g_AC_PSYNC_SLAP_FILTER_HOURS, 10);
cfg_GetBool(config, "psync_slap_enabled", g_AC_PSYNC_SLAP_ENABLED, true);
cfg_GetString(config, "kick_message", g_AC_KICK_MESSAGE, "Fuiste expulsado");
```

Si `anticheat.json` no existía, después de esto contiene:

```json
{
  "kick_message": "Fuiste expulsado",
  "psync_slap_enabled": true,
  "psync_slap_filter_hoursplayed": 10,
  "psync_slap_maxdist": 50.0
}
```

El orden de las claves depende de la versión del plugin: las versiones viejas las guardan en orden alfabético y las nuevas en el orden en que se escribieron.

## Sub-configuraciones

Un objeto dentro de una configuración se abre como otra configuración con `cfg_GetNode`, y se usa con las mismas funciones:

```pawn
new Config:config = cfg_File("logger"), loggerName[32], level;

for(new Logger:logger; logger < MAX_LOGGERS; logger++) {
    if(!GetLoggerName(logger, loggerName)) continue;

    cfg_GetNode(config, loggerName, s_LoggerData[logger][E_LOGGER_CONFIG]);
    cfg_GetInt(s_LoggerData[logger][E_LOGGER_CONFIG], "level", level, _:LOG_INFO);
    s_LoggerData[logger][E_LOGGER_LEVEL] = LogLevel:level;
}
```

```json
{
  "anticheat": { "level": 3 },
  "connections": { "level": 3 }
}
```

```pawn
bool:cfg_GetNode(Config:config, const field[], &Config:output, bool:createIfAbsent = true);
```

- Si el objeto no existe se crea vacío y se escribe en el archivo, salvo con `createIfAbsent = false` (retorna `false`).
- Si `field` existe pero no es un objeto, retorna `false`. En los dos casos de error `output` queda en `INVALID_CONFIG`.
- Pedir el mismo objeto dos veces retorna el mismo id. Se pueden anidar (`cfg_GetNode(sub, ...)`).
- Escribir en una sub-configuración guarda el archivo entero.
- `cfg_Reload` sobre una sub-configuración relee el archivo entero y actualiza todas las sub-configuraciones abiertas. Si un objeto desapareció del archivo, su sub-configuración queda vacía y los getters vuelven a escribir sus defaults.
- `cfg_Close` sobre un archivo cierra también sus sub-configuraciones.
- La clave tiene el mismo largo máximo que un nombre de archivo (`MAX_CONFIG_FILE_NAME`).
- Las sub-configuraciones ocupan slots de `MAX_CONFIG_FILES`.

## Getters

```pawn
bool:cfg_GetInt(Config:config, const field[], &output, defaultIfAbsent = CFG_NO_DEFAULT);
bool:cfg_GetFloat(Config:config, const field[], &Float:output, Float:defaultIfAbsent = CFG_NO_DEFAULT_FLOAT);
bool:cfg_GetBool(Config:config, const field[], &bool:output, bool:defaultIfAbsent = CFG_NO_DEFAULT_BOOL);
bool:cfg_GetString(Config:config, const field[], output[], const defaultIfAbsent[] = CFG_NO_DEFAULT_STRING, const size = sizeof(output));
```

| Situación | `output` | Archivo | Retorno |
|---|---|---|---|
| El campo existe con el tipo correcto | valor del archivo | — | `true` |
| No existe, con default | default | se escribe el default | `true` |
| No existe, sin default | no cambia | — | `false` |
| Existe con otro tipo | default (si hay) | no se toca | `false` |
| Configuración inválida | default (si hay) | — | `false` |

Los errores se imprimen en consola con el prefijo `[easyConfig]`.

**Por qué el default no es `0`:** Pawn no puede saber si un parámetro opcional se pasó o no. Por eso "sin default" es un valor centinela (`CFG_NO_DEFAULT`, `CFG_NO_DEFAULT_FLOAT`, ...) y `0`, `0.0`, `false` y `""` son defaults válidos.

`cfg_GetFloat` también lee enteros (`3` → `3.0`); `cfg_GetInt` no lee decimales (`3.0` es tipo incorrecto).

## Resto de la API

| Función | Uso |
|---|---|
| `Config:cfg_File(const filename[])` | Abre la configuración, o la crea vacía si el archivo no existe. Si ya estaba abierta retorna el mismo id. Retorna `INVALID_CONFIG` si el nombre es inválido, si no quedan slots o si el archivo no es un objeto JSON válido. |
| `bool:cfg_Reload(Config:config)` | Vuelve a leer el archivo (por ejemplo, para un comando de recarga). Si el JSON quedó roto, falla y se conservan los valores anteriores. |
| `bool:cfg_Close(Config:config)` | Libera la configuración. No hace falta guardar antes. |
| `bool:cfg_Save(Config:config)` | Escribe el archivo. Los getters y setters ya guardan solos. |
| `bool:cfg_HasField(Config:config, const field[])` | `true` si el campo existe, de cualquier tipo. |
| `bool:cfg_SetInt/SetFloat/SetBool/SetString(config, field, value)` | Escriben el campo y guardan el archivo. |
| `bool:cfg_IsValid(Config:config)` | |
| `bool:cfg_GetName(Config:config, output[], size)` | Nombre del archivo, o clave del objeto en una sub-configuración. |
| `Config:cfg_GetParent(Config:config)` | Configuración de la que salió una sub-configuración. `INVALID_CONFIG` si es un archivo. |

## Opciones

Se definen antes del include.

| Define | Uso |
|---|---|
| `MAX_CONFIG_FILES` | Configuraciones abiertas a la vez, contando sub-configuraciones. |
| `MAX_CONFIG_FILE_NAME` | Largo máximo del nombre de archivo o de la clave de una sub-configuración (incluye el EOS). |
| `CFG_DIRECTORY` | Carpeta dentro de scriptfiles. `""` para usar scriptfiles directamente. |
| `CFG_SCRIPTFILES_PATH` | Ruta de scriptfiles desde la raíz del servidor. El plugin `json` abre rutas desde la raíz y `fexist` desde scriptfiles, así que la librería necesita las dos. |

## Notas

- Los floats se guardan con precisión de `Float` de Pawn (32 bits): un default `0.1` queda escrito como `0.10000000149011612`. Se lee bien, pero en el archivo se ve así; si molesta, editar el valor a mano.
- Cada default escrito guarda el archivo completo al momento. Está pensado para cargas al iniciar, no para escribir en cada tick.

## Pruebas

`gamemodes/test.pwn` prueba toda la API al iniciar e imprime `[test] easyconfig: N ok, 0 fallidas`. Después el servidor queda abierto para probar a mano con comandos RCON.

Necesita:

- Los plugins `json` y `sscanf` (2.8.3, el de NeshyRP).
- La carpeta `scriptfiles/config/`.
- El filterscript `filterscripts/rcon_fix`: SA-MP 0.3.7 no llama `OnRconCommand` en el gamemode si ningún filterscript lo define.

```
plugins json sscanf
filterscripts rcon_fix
gamemode0 test
```

Compilar el gamemode desde `gamemodes/` y el filterscript desde `filterscripts/`. Con `TEST_EXIT=1` en la línea del compilador, el servidor se cierra al terminar las pruebas.

### Comandos

Se escriben en la consola del servidor. Una ruta es `archivo` o `archivo.clave.clave` para sub-configuraciones; el tipo es `int`, `float`, `bool` o `string`.

| Comando | Uso |
|---|---|
| `cfg_help` | Lista los comandos. |
| `cfg_list` | Configuraciones abiertas, con su id. |
| `cfg_create <ruta>` | Crea el archivo y los objetos que falten, sin escribir campos. Avisa si ya existía. |
| `cfg_cat <archivo>` | Muestra el `.json`. |
| `cfg_get <ruta> <tipo> <campo>` | Lee un campo. |
| `cfg_set <ruta> <tipo> <campo> <valor>` | Escribe un campo. Crea el archivo y los objetos que falten. Un `string` puede tener espacios. |
| `cfg_has <ruta> <campo>` | Indica si el campo existe. |
| `cfg_reload <ruta>` | Relee el archivo. |
| `cfg_close <ruta>` | Cierra la configuración y sus sub-configuraciones. |
| `cfg_test` | Vuelve a correr las pruebas. |

Solo `cfg_create` y `cfg_set` crean cosas; el resto falla si el archivo o el objeto no existe.

```
cfg_set anticheat.psync float maxdist 50.5
cfg_get anticheat.psync float maxdist
cfg_cat anticheat
```
