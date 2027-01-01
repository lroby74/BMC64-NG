

#ifndef __CHAR_UNSIGNED__
#error "third_party/uci_http wants unsigned chars: -funsigned-char in the Makefile"
#endif
#include "multipart.h"
#include <stdio.h>
#include <string.h>

typedef enum {
    eInit = 0,
    eBinary,
    eDitch,
    eHeader,
    eData,
    eTerminated,
} stream_state_t;

typedef struct _FileStream
{
    stream_state_t state;
    const char *type;
    char *boundary;
    int boundary_length;
    int match_state;
    char header[1024];
    int header_size;
    char data[4096];
    int data_size;
    int field_count;
    HTTPHeaderField fields[8];
    BODY_DATABLOCK_CB block_cb;
    void *block_context;
} FileStream_t;




















static void _ParseMultiPartHeader(FileStream_t *stream)
{
    char *p = (char *)stream->header + 2;
    char *lines[8] = {0};
    int line = 0;
    p[stream->header_size] = 0;



    for(line = 0; line < 8; line++) {
        lines[line] = strsep(&p, "\r");
        if (!p) {
            break;
        }
        p++;
        if (!lines[line] || ! *(lines[line])) {
            break;
        }
    }





    int count = 0;
    for(line = 0; line < 8; line++) {
        if (!lines[line] || ! *(lines[line])) {
            break;
        }
        p = lines[line];
        stream->fields[count].key = strsep(&p, ":");
        if (p) {
            while(*p == ' ') {
                p++;
            }
            stream->fields[count].value = p;

            count++;
        } else {
            break;
        }
    }
    stream->field_count = count;

    if (stream->block_cb) {
        BodyDataBlock_t block = { eSubHeader, (const char *)stream->fields, count, stream->block_context };
        stream->block_cb(&block);
    }
}

void attachment_block_debug(BodyDataBlock_t *block)
{
    HTTPHeaderField *f;
    switch(block->type) {
        case eStart:
            printf("--- Start of Body --- (Type: %s)\n", block->data);
            break;
        case eDataStart:
            printf("--- Raw Data Start ---\n");
            break;
        case eSubHeader:
            printf("--- SubHeader ---\n");
            f = (HTTPHeaderField *)block->data;
            for(int i=0; i < block->length; i++) {
                printf("%s => '%s'\n", f[i].key, f[i].value);
            }
            break;
        case eDataBlock:
            printf("--- Data (%d bytes)\n", block->length);
            break;
        case eDataEnd:
            printf("--- End of Data ---\n");
            break;
        case eTerminate:
            printf("--- End of Body ---\n");
            break;
        case eAbort:
            printf("--- Body Aborted ---\n");
            break;
    }
}

static void expunge(FileStream_t *stream)
{
    if (stream->block_cb) {
        BodyDataBlock_t block = (BodyDataBlock_t){ eDataBlock, stream->data, stream->data_size, stream->block_context };
        stream->block_cb(&block);
    }
    stream->data_size = 0;
}

static int filestream_in(void *context, const uint8_t *buf, int len)
{
    FileStream_t *stream = (FileStream_t *)context;

    static const char c_header_end[5] = "\r\n\r\n";
    const char *b;






    if (len < 0) {
        if (stream->block_cb) {
            BodyDataBlock_t block = { eAbort, NULL, 0, stream->block_context };
            stream->block_cb(&block);
        }
        if (stream->boundary) {
            free(stream->boundary);
        }
        free(stream);
        return len;
    }

    switch (stream->state) {
        case eInit:

            if (stream->block_cb) {
                BodyDataBlock_t block = { eStart, stream->type, (int)strlen(stream->type), stream->block_context };
                stream->block_cb(&block);
            }
            if (!strncasecmp(stream->type, "multipart", 9)) {
                b = strstr(stream->type, "boundary=");
                if (b) {
                    len = strlen(b+9);
                    stream->boundary = (char *)malloc(len + 5);
                    if (stream->boundary) {
                        stream->boundary[0] = '\r';
                        stream->boundary[1] = '\n';
                        stream->boundary[2] = '-';
                        stream->boundary[3] = '-';
                        strcpy(stream->boundary + 4, b + 9);
                        stream->boundary[len+4] = 0;
                        stream->boundary_length = strlen(stream->boundary);
                        stream->match_state = 2;
                        stream->state = eDitch;
                        return 0;
                    }



                    len = 0;
                } else {
                    printf("boundary not found in multipart\n");
                }
            }
            if (stream->block_cb) {
                BodyDataBlock_t block = { eDataStart, stream->type, (int)strlen(stream->type), stream->block_context };
                stream->block_cb(&block);
            }

            stream->state = eBinary;
            break;

        case eBinary:
            if (len == 0) {
                if (stream->block_cb) {
                    BodyDataBlock_t block = { eDataEnd, NULL, 0, stream->block_context };
                    stream->block_cb(&block);
                }
                if (stream->block_cb) {
                    BodyDataBlock_t block = { eTerminate, NULL, 0, stream->block_context };
                    stream->block_cb(&block);
                }

                free(stream);
            } else {
                if (stream->block_cb) {
                    BodyDataBlock_t block = { eDataBlock, (const char *)buf, len, stream->block_context };
                    stream->block_cb(&block);
                }
            }
            break;

        case eDitch:
        case eData:
        case eHeader:


            for(int i=0;i<len;i++) {
                if (stream->state != eHeader) {
                    if (stream->match_state == stream->boundary_length) {
                        stream->match_state = 0;
                        if (stream->data_size) {
                            expunge(stream);
                        }
                        if ((stream->block_cb) && (stream->state == eData)) {
                            BodyDataBlock_t block = { eDataEnd, NULL, 0, stream->block_context };
                            stream->block_cb(&block);
                        }


                        stream->state = eHeader;
                        stream->header_size = 0;
                    } else if (buf[i] == stream->boundary[stream->match_state]) {
                        stream->match_state++;
                    } else if (stream->match_state != 0) {
                        switch(stream->state) {
                            case eHeader:



                                if (stream->header_size + stream->match_state <= (int)sizeof(stream->header) - 3) {
                                    memcpy(stream->header + stream->header_size, stream->boundary, stream->match_state);
                                    stream->header_size += stream->match_state;
                                }
                                break;
                            case eData:

                                for(int j=0;j<stream->match_state;j++) {
                                    stream->data[stream->data_size++] = stream->boundary[j];
                                    if (stream->data_size == 4096) {
                                        expunge(stream);
                                    }
                                }
                                break;
                            default:
                                printf("unknown state %c\n", buf[i]);
                        }
                        if (buf[i] == stream->boundary[0]) {
                            stream->match_state = 1;
                        } else {
                            stream->match_state = 0;
                        }
                    }
                } else {

                    if (stream->match_state == 4) {
                        stream->match_state = 0;

                        _ParseMultiPartHeader(stream);

                        stream->state = eData;
                        stream->header_size = 0;
                    } else if (buf[i] == c_header_end[stream->match_state]) {
                        stream->match_state++;
                    } else {
                        stream->match_state = 0;
                    }
                }

                switch(stream->state) {
                    case eData:
                        if (stream->match_state == 0) {
                            stream->data[stream->data_size++] = buf[i];
                            if (stream->data_size == 4096) {
                                expunge(stream);
                            }
                        }
                        break;
                    case eHeader:



                        if (stream->header_size < (int)sizeof(stream->header) - 3) {
                            stream->header[stream->header_size++] = buf[i];
                        }
                        break;
                    case eDitch:
                        break;
                    default:
                        printf("store %d %c\n", stream->state, buf[i]);
                }
            }
            if (len == 0) {
                stream->state = eTerminated;
                if (stream->data_size) {
                    expunge(stream);
                    if (stream->block_cb) {
                        BodyDataBlock_t block = { eDataEnd, NULL, 0, stream->block_context };
                        stream->block_cb(&block);
                    }
                }
                if (stream->block_cb) {
                    BodyDataBlock_t block = { eTerminate, NULL, 0, stream->block_context };
                    stream->block_cb(&block);
                }
                if(stream->boundary) {
                    free(stream->boundary);
                }
                free(stream);
            }
            break;

        default:
            printf("Unexpected state filestream_in\n");

    }
    return len;
}

void setup_multipart(HTTPReqMessage *req, BODY_DATABLOCK_CB data_cb, void *data_context)
{
    FileStream_t *stream = (FileStream_t *)malloc(sizeof(FileStream_t));
    if (!stream) {


        req->BodyCB = NULL;
        req->BodyContext = NULL;
        return;
    }
    req->BodyCB = &filestream_in;
    memset(stream, 0, sizeof(FileStream_t));
    req->BodyContext = stream;
    stream->type = req->ContentType ? req->ContentType : "";
    stream->block_cb = data_cb;
    stream->block_context = data_context;
    filestream_in(stream, NULL, 0);
}
