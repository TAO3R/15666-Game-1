# (TODO: your game's title)

Author: (Tao Jin / tjin2)

Design: (A sanke game which has enemies that the snake cannot touch.)

Screen Shot:

![Screen Shot](screenshot.png)

How Your Asset Pipeline Works:

I first read the png file into std::vector< glm::u8vec4 > and store it.
Inside the constructor of PlayMode, I read the bottom line (line 0 when origin = leftButtomOrigin) 4 pixels at a time into palettes.
Line 1 - 5 are tiles, and the order they appear align with the order of palettes they are going to use.
I used a `find_color` method to assign bits to a pixel in a tile based on the index of the color they are using in the palette.
I hard-coded sprites and background to use tiles with palettes at certain index.

I used [this png](assets\asset_8_compact.png) as source, and the processed file is "dist\asset.txt".

How To Play:

4 arrow keys for direction, aim for greens (food) and avoid reads (enemies) or self.

This game was built with [NEST](NEST.md).

