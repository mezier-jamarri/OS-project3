#include "server.h"

extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct room_node *room_head;
extern char *server_MOTD;

static void start_read() {
   pthread_mutex_lock(&mutex);
   numReaders++;
   if (numReaders == 1) {
      pthread_mutex_lock(&rw_lock);
   }
   pthread_mutex_unlock(&mutex);
}

static void end_read() {
   pthread_mutex_lock(&mutex);
   numReaders--;
   if (numReaders == 0) {
      pthread_mutex_unlock(&rw_lock);
   }
   pthread_mutex_unlock(&mutex);
}

char *trimwhitespace(char *str) {
   char *end;
   while (isspace((unsigned char)*str)) str++;
   if (*str == 0) return str;
   end = str + strlen(str) - 1;
   while (end > str && isspace((unsigned char)*end)) end--;
   end[1] = '\0';
   return str;
}

static void cleanup_client(int client) {
   pthread_mutex_lock(&rw_lock);
   struct node *user = findSocketU(head, client);
   if (user != NULL) {
      removeUserFromAllRooms(room_head, user);
      removeAllDMs(head, user);
      head = deleteSocketU(head, client);
   }
   pthread_mutex_unlock(&rw_lock);
   close(client);
}

void *client_receive(void *ptr) {
   int client = *(int *) ptr;
   free(ptr);

   int received, i;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];
   char tmpbuf[MAXBUFF];
   char cmd[MAXBUFF], username[30];
   char *arguments[80];

   send(client, server_MOTD, strlen(server_MOTD), 0);

   // Create guest user and add to Lobby
   sprintf(username, "guest%d", client);
   pthread_mutex_lock(&rw_lock);
   head = insertFirstU(head, client, username);
   struct node *newUser = findSocketU(head, client);
   struct room_node *lobby = findRoom(room_head, DEFAULT_ROOM);
   if (lobby == NULL) {
      room_head = createRoom(room_head, DEFAULT_ROOM);
      lobby = findRoom(room_head, DEFAULT_ROOM);
   }
   addUserToRoom(lobby, newUser);
   pthread_mutex_unlock(&rw_lock);

   while (1) {
      memset(buffer, 0, MAXBUFF);
      received = read(client, buffer, MAXBUFF - 1);

      if (received <= 0) {
         cleanup_client(client);
         break;
      }

      buffer[received] = '\0';
      strcpy(cmd, buffer);
      strcpy(sbuffer, buffer);

      // Tokenize input
      arguments[0] = strtok(cmd, delimiters);
      i = 0;
      while (arguments[i] != NULL) {
         strcpy(arguments[i], trimwhitespace(arguments[i]));
         arguments[++i] = strtok(NULL, delimiters);
      }

      if (arguments[0] == NULL || strlen(arguments[0]) == 0) {
         sprintf(buffer, "\nchat>");
         send(client, buffer, strlen(buffer), 0);
         continue;
      }

      if (strcmp(arguments[0], "create") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            printf("create room: %s\n", arguments[1]);
            pthread_mutex_lock(&rw_lock);
            room_head = createRoom(room_head, arguments[1]);
            pthread_mutex_unlock(&rw_lock);
            sprintf(buffer, "\nchat>");
         } else {
            sprintf(buffer, "Usage: create <room>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "join") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            printf("join room: %s\n", arguments[1]);
            pthread_mutex_lock(&rw_lock);
            struct node *user = findSocketU(head, client);
            struct room_node *room = findRoom(room_head, arguments[1]);
            if (room != NULL && user != NULL) {
               addUserToRoom(room, user);
               sprintf(buffer, "\nchat>");
            } else {
               sprintf(buffer, "Room '%s' does not exist.\nchat>", arguments[1]);
            }
            pthread_mutex_unlock(&rw_lock);
         } else {
            sprintf(buffer, "Usage: join <room>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "leave") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            printf("leave room: %s\n", arguments[1]);
            pthread_mutex_lock(&rw_lock);
            struct node *user = findSocketU(head, client);
            struct room_node *room = findRoom(room_head, arguments[1]);
            if (room != NULL && user != NULL) {
               removeUserFromRoom(room, user);
            }
            pthread_mutex_unlock(&rw_lock);
            sprintf(buffer, "\nchat>");
         } else {
            sprintf(buffer, "Usage: leave <room>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "connect") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            printf("connect to user: %s\n", arguments[1]);
            pthread_mutex_lock(&rw_lock);
            struct node *user = findSocketU(head, client);
            struct node *target = findU(head, arguments[1]);
            if (user != NULL && target != NULL && user != target) {
               addDM(user, target);
               sprintf(buffer, "\nchat>");
            } else {
               sprintf(buffer, "User '%s' not found.\nchat>", arguments[1]);
            }
            pthread_mutex_unlock(&rw_lock);
         } else {
            sprintf(buffer, "Usage: connect <user>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "disconnect") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            printf("disconnect from user: %s\n", arguments[1]);
            pthread_mutex_lock(&rw_lock);
            struct node *user = findSocketU(head, client);
            struct node *target = findU(head, arguments[1]);
            if (user != NULL && target != NULL) {
               removeDM(user, target);
            }
            pthread_mutex_unlock(&rw_lock);
            sprintf(buffer, "\nchat>");
         } else {
            sprintf(buffer, "Usage: disconnect <user>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "rooms") == 0) {
         printf("List all the rooms\n");
         buffer[0] = '\0';
         start_read();
         struct room_node *r = room_head;
         while (r != NULL) {
            strcat(buffer, r->name);
            strcat(buffer, "\n");
            r = r->next;
         }
         end_read();
         strcat(buffer, "\nchat>");
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "users") == 0) {
         printf("List all the users\n");
         buffer[0] = '\0';
         start_read();
         struct node *u = head;
         while (u != NULL) {
            strcat(buffer, u->username);
            strcat(buffer, "\n");
            u = u->next;
         }
         end_read();
         strcat(buffer, "\nchat>");
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "login") == 0) {
         if (arguments[1] != NULL && strlen(arguments[1]) > 0) {
            pthread_mutex_lock(&rw_lock);
            struct node *user = findSocketU(head, client);
            if (findU(head, arguments[1]) == NULL && user != NULL) {
               strncpy(user->username, arguments[1], sizeof(user->username) - 1);
               user->username[sizeof(user->username) - 1] = '\0';
               sprintf(buffer, "\nchat>");
            } else {
               sprintf(buffer, "Username '%s' is already taken.\nchat>", arguments[1]);
            }
            pthread_mutex_unlock(&rw_lock);
         } else {
            sprintf(buffer, "Usage: login <username>\nchat>");
         }
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "help") == 0) {
         sprintf(buffer, "login <username> - \"login with username\" \ncreate <room> - \"create a room\" \njoin <room> - \"join a room\" \nleave <room> - \"leave a room\" \nusers - \"list all users\" \nrooms -  \"list all rooms\" \nconnect <user> - \"connect to user\" \ndisconnect <user> - \"disconnect from user\" \nexit - \"exit chat\" \n\nchat>");
         send(client, buffer, strlen(buffer), 0);
      }
      else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0) {
         cleanup_client(client);
         break;
      }
      else {
         // Selective message routing: send once to every user sharing a room or DM
         start_read();
         struct node *sender = findSocketU(head, client);
         if (sender != NULL) {
            char *clean_msg = trimwhitespace(sbuffer);
            snprintf(tmpbuf, MAXBUFF, "\n::%s> %s\nchat>", sender->username, clean_msg);

            struct node *curr = head;
            while (curr != NULL) {
               if (curr->socket != client) {
                  if (shareRoom(room_head, sender, curr) || isDMConnected(sender, curr)) {
                     send(curr->socket, tmpbuf, strlen(tmpbuf), 0);
                  }
               }
               curr = curr->next;
            }
         }
         end_read();

         sprintf(buffer, "chat>");
         send(client, buffer, strlen(buffer), 0);
      }
   }
   return NULL;
}