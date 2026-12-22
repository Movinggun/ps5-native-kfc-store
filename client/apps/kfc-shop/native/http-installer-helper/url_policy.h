#ifndef KFC_HTTP_INSTALLER_URL_POLICY_H
#define KFC_HTTP_INSTALLER_URL_POLICY_H

/* Accept only the signed package-ticket URL shape emitted by KFC Shop. */
int kfc_allowed_ticket_url(const char *url);

#endif
