# Menu Flotante (Geode)

Mod para Geometry Dash con un botón flotante que se puede mover a cualquier parte de la pantalla.

- **Tocar** el botón verde "M" abre/cierra el menú.
- **Arrastrar** el botón lo mueve (la posición se guarda).
- El panel se coloca solo al lado del botón para no salirse de la pantalla.

## Opciones

| Opción | Qué hace |
|---|---|
| Noclip | No mueres al chocar |
| Speedhack | Cambia la velocidad del juego (botones `-` / `+`, de 0.1x a 10x) |
| Hitbox | Muestra las hitboxes en el nivel |
| SaltaHack | Puedes saltar en el aire |
| CopyLevel | Muestra el botón de clonar en cualquier nivel descargado |
| Icons Unlocked All | Todos los iconos y colores desbloqueados |

## Compilar

Necesitas el [Geode SDK](https://docs.geode-sdk.org/getting-started/) instalado y la variable `GEODE_SDK` configurada.

```
geode build
```

El resultado es un archivo `.geode` que va en la carpeta `geode/mods` de tu juego.

Si no puedes compilar en tu equipo: sube esta carpeta a un repositorio de GitHub y el workflow de
`.github/workflows/build.yml` compila el mod para **Android 32 bits** (lo descargas en la pestaña *Actions*,
dentro de "Build Output" sale el archivo `.geode`).

Para compilar localmente: `geode build --platform android32` (necesitas el Android NDK configurado con `geode sdk install-binaries`).
