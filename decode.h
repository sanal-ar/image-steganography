#ifndef DECODE_H
#define DECODE_H

typedef struct DecodeInfo
{
    char stego_name[30];
    FILE *stego_img;

    char output_secret_fname[30];
    FILE *secret_fname;

} DecodeInfo;

/* Read and validate Decode args from argv */
Status validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(char *argv[], DecodeInfo *decInfo);

/* Open the encoded image file and skip the header section */
Status open_img_file(DecodeInfo *decInfo);

/* Decode the magic string present in the image and compare with our magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Decode the secret file extension and concatenate that extension with the output file name */
Status decode_secret_file_extn(DecodeInfo *encInfo);

/* Decode the secret message from the image and store it in the output file*/
Status decode_secret_file_data(DecodeInfo *encInfo);

/* Decode 1 byte from LSB of image data array */
char decode_1byte_from_lsb(char *buffer_8);

/* Decode 4byte(int) from LSB of image data array */
int decode_4byte_from_lsb(char *buffer_32);

#endif
